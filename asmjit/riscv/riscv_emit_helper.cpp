// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/axl/bit_set_ops.h>
#include <asmjit/core/type.h>
#include <asmjit/riscv/riscv_emit_helper_p.h>
#include <asmjit/riscv/riscv_formatter_p.h>
#include <asmjit/riscv/riscv_globals.h>
#include <asmjit/riscv/riscv_inst_api_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

// riscv::EmitHelper - Helpers
// ===========================

static ASMJIT_INLINE_NODEBUG bool is_64bit_environment(const BaseEmitter* emitter) noexcept {
  return !emitter->environment().is_32bit();
}

[[nodiscard]]
static ASMJIT_INLINE Gp native_gp(const BaseEmitter* emitter, uint32_t reg_id) noexcept {
  return is_64bit_environment(emitter) ? Gp::make_r64(reg_id) : Gp::make_r32(reg_id);
}

//! Returns a temporary register `t0` (`x5`) used to materialize addresses and
//! constants. This register is never used by the register allocator.
[[nodiscard]]
static ASMJIT_INLINE Gp scratch_reg_0(const BaseEmitter* emitter) noexcept {
  return native_gp(emitter, Gp::kIdT0);
}

//! Returns a temporary register `t1` (`x6`) used as a scratch when building constants.
[[nodiscard]]
static ASMJIT_INLINE Gp scratch_reg_1(const BaseEmitter* emitter) noexcept {
  return native_gp(emitter, Gp::kIdT1);
}

static bool is_fits_signed_bits(int64_t value, uint32_t bit_count) noexcept {
  int64_t min_value = -int64_t(1) << (bit_count - 1);
  int64_t max_value = (int64_t(1) << (bit_count - 1)) - 1;
  return value >= min_value && value <= max_value;
}

static Error emit_load_imm32(BaseEmitter* emitter, const Gp& dst, int64_t value) noexcept {
  if (is_fits_signed_bits(value, 12)) {
    return emitter->emit(Inst::kIdAddi, dst, native_gp(emitter, Gp::kIdZero), Imm(value));
  }

  int64_t hi = (value + 0x800) >> 12;
  int64_t lo = value - (hi << 12);

  ASMJIT_PROPAGATE(emitter->emit(Inst::kIdLui, dst, Imm(hi & 0xFFFFF)));
  if (lo != 0) {
    ASMJIT_PROPAGATE(emitter->emit(Inst::kIdAddi, dst, dst, Imm(lo)));
  }

  return Error::kOk;
}

//! Loads a 64-bit immediate into `dst`.
static Error emit_load_imm64(BaseEmitter* emitter, const Gp& dst, uint64_t value) noexcept {
  if (is_64bit_environment(emitter)) {
    int64_t s_value = int64_t(value);

    if (is_fits_signed_bits(s_value, 32)) {
      return emit_load_imm32(emitter, dst, s_value);
    }

    uint64_t hi = value >> 32;
    uint32_t lo = uint32_t(value);

    if (hi <= 0x7FFFFFFFu) {
      Gp tmp = scratch_reg_1(emitter);

      ASMJIT_PROPAGATE(emit_load_imm32(emitter, dst, int64_t(hi)));
      ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSlli, dst, dst, Imm(32)));

      // Zero-extend the low 32 bits before they are merged with the high part.
      ASMJIT_PROPAGATE(emit_load_imm32(emitter, tmp, int64_t(lo)));
      ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSlli, tmp, tmp, Imm(32)));
      ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSrli, tmp, tmp, Imm(32)));
      ASMJIT_PROPAGATE(emitter->emit(Inst::kIdOr, dst, dst, tmp));

      return Error::kOk;
    }
  }

  return emit_load_imm32(emitter, dst, int64_t(value));
}

//! Emits `dst = src + imm`.
static Error emit_add_imm(BaseEmitter* emitter, const Gp& dst, const Gp& src, int64_t imm) noexcept {
  if (is_fits_signed_bits(imm, 12)) {
    return emitter->emit(Inst::kIdAddi, dst, src, Imm(imm));
  }

  Gp tmp = scratch_reg_0(emitter);
  ASMJIT_PROPAGATE(emit_load_imm64(emitter, tmp, uint64_t(imm)));
  return emitter->emit(Inst::kIdAdd, dst, src, tmp);
}

static Error emit_load_store(BaseEmitter* emitter,
                             InstId inst_id,
                             uint32_t reg_id,
                             const Gp& base,
                             int64_t offset) noexcept {
  Gp reg = native_gp(emitter, reg_id);

  if (is_fits_signed_bits(offset, 12)) {
    Mem mem(base, int32_t(offset));
    return emitter->emit(inst_id, reg, mem);
  }

  Gp tmp = scratch_reg_0(emitter);
  ASMJIT_PROPAGATE(emit_add_imm(emitter, tmp, base, offset));

  Mem mem(tmp, 0);
  return emitter->emit(inst_id, reg, mem);
}

static InstId load_inst_for(BaseEmitter* emitter, TypeId type_id, uint32_t size) noexcept {
  bool is_signed = TypeUtils::is_int(type_id) && (uint32_t(type_id) & 1u) == 0u;

  switch (size) {
    case 1: return is_signed ? Inst::kIdLb : Inst::kIdLbu;
    case 2: return is_signed ? Inst::kIdLh : Inst::kIdLhu;
    case 4: return (is_64bit_environment(emitter) && !is_signed) ? Inst::kIdLwu : Inst::kIdLw;
    case 8: return Inst::kIdLd;
    default: return Inst::kIdNone;
  }
}

static InstId store_inst_for(uint32_t size) noexcept {
  switch (size) {
    case 1: return Inst::kIdSb;
    case 2: return Inst::kIdSh;
    case 4: return Inst::kIdSw;
    case 8: return Inst::kIdSd;
    default: return Inst::kIdNone;
  }
}

static Error emit_gp_mem_move(BaseEmitter* emitter,
                              const Operand_& reg_op,
                              const Operand_& mem_op,
                              TypeId type_id,
                              bool is_load,
                              const char* comment) noexcept {
  uint32_t size = TypeUtils::size_of(type_id);
  uint32_t native_size = is_64bit_environment(emitter) ? 8u : 4u;

  if (ASMJIT_UNLIKELY(size == 0 || size > 8u)) {
    return make_error(Error::kInvalidState);
  }

  if (size > native_size) {
    size = native_size;
  }

  uint32_t reg_id = reg_op.as<Reg>().id();
  const BaseMem& mem = mem_op.as<BaseMem>();

  InstId inst_id = is_load ? load_inst_for(emitter, type_id, size)
                           : store_inst_for(size);

  if (ASMJIT_UNLIKELY(inst_id == Inst::kIdNone)) {
    return make_error(Error::kInvalidState);
  }

  // Register-home memory operands are resolved into a stack slot by the register
  // allocator's rewrite pass - keep them untouched.
  if (mem.is_reg_home()) {
    emitter->set_inline_comment(comment);
    return emitter->emit(inst_id, native_gp(emitter, reg_id), mem_op);
  }

  if (!mem.has_base_reg()) {
    return make_error(Error::kInvalidAddress);
  }

  Gp base = native_gp(emitter, mem.base_id());
  int64_t offset = mem.offset();

  emitter->set_inline_comment(comment);
  return emit_load_store(emitter, inst_id, reg_id, base, offset);
}

// riscv::EmitHelper - Emit Operations
// ===================================

ASMJIT_FAVOR_SIZE Error EmitHelper::emit_reg_move(
  const Operand_& dst_,
  const Operand_& src_, TypeId type_id, const char* comment) {

  BaseEmitter* emitter = _emitter;

  // Invalid or abstract TypeIds are not allowed.
  ASMJIT_ASSERT(TypeUtils::is_valid(type_id) && !TypeUtils::is_abstract(type_id));

  if (dst_.is_reg() && src_.is_mem()) {
    return emit_gp_mem_move(emitter, dst_, src_, type_id, true, comment);
  }

  if (dst_.is_mem() && src_.is_reg()) {
    return emit_gp_mem_move(emitter, src_, dst_, type_id, false, comment);
  }

  if (dst_.is_reg() && src_.is_reg()) {
    const Reg& dst = dst_.as<Reg>();
    const Reg& src = src_.as<Reg>();

    if (!dst.is_gp() || !src.is_gp()) {
      return make_error(Error::kInvalidState);
    }

    emitter->set_inline_comment(comment);
    return emitter->emit(Inst::kIdAddi, native_gp(emitter, dst.id()), native_gp(emitter, src.id()), Imm(0));
  }

  emitter->set_inline_comment(nullptr);
  return make_error(Error::kInvalidState);
}

Error EmitHelper::emit_reg_swap(
  const Reg& a,
  const Reg& b, const char* comment) {

  axl::maybe_unused(a, b, comment);
  return make_error(Error::kInvalidState);
}

Error EmitHelper::emit_arg_move(
  const Reg& dst_, TypeId dst_type_id,
  const Operand_& src_, TypeId src_type_id, const char* comment) {

  axl::maybe_unused(dst_type_id);

  if (!dst_.is_gp()) {
    return make_error(Error::kInvalidState);
  }

  if (src_.is_reg()) {
    if (!src_.as<Reg>().is_gp()) {
      return make_error(Error::kInvalidState);
    }

    return emit_reg_move(dst_, src_, src_type_id, comment);
  }

  if (src_.is_mem()) {
    return emit_gp_mem_move(_emitter, dst_, src_, src_type_id, true, comment);
  }

  return make_error(Error::kInvalidState);
}

// riscv::EmitHelper - Prolog & Epilog
// ===================================

ASMJIT_FAVOR_SIZE Error EmitHelper::emit_prolog(const FuncFrame& frame) {
  BaseEmitter* emitter = _emitter;

  if (ASMJIT_UNLIKELY(frame.has_dynamic_alignment())) {
    return make_error(Error::kInvalidState);
  }

  Gp sp = native_gp(emitter, Gp::kIdSp);
  Gp fp = native_gp(emitter, Gp::kIdFp);

  // The stack frame is adjusted as a whole - the save area is addressed relatively
  // to the new stack pointer.
  uint32_t stack_adjustment = frame.final_stack_size();

  // Adjust the stack pointer first, so the save area is addressed relatively to the new SP.
  if (stack_adjustment != 0) {
    ASMJIT_PROPAGATE(emit_add_imm(emitter, sp, sp, -int64_t(stack_adjustment)));
  }

  // Save all dirty callee-saved registers. As RISC-V doesn't provide push/pop
  // instructions all registers are part of the extra save area.
  uint32_t offset = frame.extra_reg_save_offset();
  uint32_t slot_size = frame.save_restore_reg_size(RegGroup::kGp);
  InstId store_inst = store_inst_for(is_64bit_environment(emitter) ? 8u : 4u);

  RegMask saved_regs = frame.saved_regs(RegGroup::kGp);
  axl::BitWordIterator<uint32_t> it(saved_regs);

  while (it.has_next()) {
    uint32_t reg_id = it.next();
    ASMJIT_PROPAGATE(emit_load_store(emitter, store_inst, reg_id, sp, int64_t(offset)));
    offset += slot_size;
  }

  // Setup the frame pointer (points to the caller's stack pointer).
  if (frame.has_preserved_fp()) {
    ASMJIT_PROPAGATE(emit_add_imm(emitter, fp, sp, int64_t(stack_adjustment)));
  }

  return Error::kOk;
}

ASMJIT_FAVOR_SIZE Error EmitHelper::emit_epilog(const FuncFrame& frame) {
  BaseEmitter* emitter = _emitter;

  if (ASMJIT_UNLIKELY(frame.has_dynamic_alignment())) {
    return make_error(Error::kInvalidState);
  }

  Gp sp = native_gp(emitter, Gp::kIdSp);
  Gp ra = native_gp(emitter, Gp::kIdLr);

  uint32_t stack_adjustment = frame.final_stack_size();

  // Restore all dirty callee-saved registers.
  uint32_t offset = frame.extra_reg_save_offset();
  uint32_t slot_size = frame.save_restore_reg_size(RegGroup::kGp);
  InstId load_inst = load_inst_for(emitter, TypeId::kUInt64, is_64bit_environment(emitter) ? 8u : 4u);

  RegMask saved_regs = frame.saved_regs(RegGroup::kGp);
  axl::BitWordIterator<uint32_t> it(saved_regs);

  while (it.has_next()) {
    uint32_t reg_id = it.next();
    ASMJIT_PROPAGATE(emit_load_store(emitter, load_inst, reg_id, sp, int64_t(offset)));
    offset += slot_size;
  }

  if (stack_adjustment != 0) {
    ASMJIT_PROPAGATE(emit_add_imm(emitter, sp, sp, int64_t(stack_adjustment)));
  }

  // Return - `jalr zero, ra, 0`.
  return emitter->emit(Inst::kIdJalr, native_gp(emitter, Gp::kIdZero), ra, Imm(0));
}

static Error ASMJIT_CDECL Emitter_emit_prolog(BaseEmitter* emitter, const FuncFrame& frame) {
  EmitHelper emit_helper(emitter);
  return emit_helper.emit_prolog(frame);
}

static Error ASMJIT_CDECL Emitter_emit_epilog(BaseEmitter* emitter, const FuncFrame& frame) {
  EmitHelper emit_helper(emitter);
  return emit_helper.emit_epilog(frame);
}

static Error ASMJIT_CDECL Emitter_emit_args_assignment(BaseEmitter* emitter, const FuncFrame& frame, const FuncArgsAssignment& args) {
  EmitHelper emit_helper(emitter);
  return emit_helper.emit_args_assignment(frame, args);
}

void init_emitter_funcs(BaseEmitter* emitter) noexcept {
  emitter->_funcs.emit_prolog = Emitter_emit_prolog;
  emitter->_funcs.emit_epilog = Emitter_emit_epilog;
  emitter->_funcs.emit_args_assignment = Emitter_emit_args_assignment;

#ifndef ASMJIT_NO_LOGGING
  emitter->_funcs.format_instruction = FormatterInternal::format_instruction;
#endif

#ifndef ASMJIT_NO_INTROSPECTION
  emitter->_funcs.validate = InstInternal::validate;
#endif
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
