// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_COMPILER)

#include <asmjit/axl/bit_set_ops.h>
#include <asmjit/core/cpu_info.h>
#include <asmjit/core/formatter_p.h>
#include <asmjit/core/globals.h>
#include <asmjit/core/type.h>
#include <asmjit/riscv/riscv_assembler.h>
#include <asmjit/riscv/riscv_compiler.h>
#include <asmjit/riscv/riscv_emit_helper_p.h>
#include <asmjit/riscv/riscv_inst_api_p.h>
#include <asmjit/riscv/riscv_inst_db.h>
#include <asmjit/riscv/riscv_ra_pass_p.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

// riscv::RISCRAPass - Helpers
// ===========================

[[nodiscard]]
static inline RATiedFlags ra_use_out_flags_from_rw_flags(OpRWFlags rw_flags) noexcept {
  static constexpr RATiedFlags map[] = {
    RATiedFlags::kNone,
    RATiedFlags::kRead  | RATiedFlags::kUse, // kRead
    RATiedFlags::kWrite | RATiedFlags::kOut, // kWrite
    RATiedFlags::kRW    | RATiedFlags::kUse, // kRW
  };

  return map[uint32_t(rw_flags & OpRWFlags::kRW)];
}

[[nodiscard]]
static inline RATiedFlags ra_reg_rw_flags(OpRWFlags flags) noexcept {
  return ra_use_out_flags_from_rw_flags(flags);
}

[[nodiscard]]
static inline RATiedFlags ra_mem_base_rw_flags(OpRWFlags flags) noexcept {
  constexpr uint32_t shift = axl::ctz_const(OpRWFlags::kMemBaseRW);
  return ra_use_out_flags_from_rw_flags(OpRWFlags(uint32_t(flags) >> shift) & OpRWFlags::kRW);
}

[[nodiscard]]
static inline Gp native_gp(const BaseEmitter* emitter, uint32_t reg_id) noexcept {
  return emitter->environment().is_32bit() ? Gp::make_r32(reg_id) : Gp::make_r64(reg_id);
}

[[nodiscard]]
static inline TypeId native_int_type(const BaseEmitter* emitter) noexcept {
  return emitter->environment().is_32bit() ? TypeId::kUInt32 : TypeId::kUInt64;
}

static inline bool is_fits_signed_bits(int64_t value, uint32_t bit_count) noexcept {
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

static Error emit_load_imm(BaseEmitter* emitter, const Gp& dst, int64_t value) noexcept {
  if (emitter->environment().is_32bit()) {
    return emit_load_imm32(emitter, dst, value);
  }

  if (is_fits_signed_bits(value, 32)) {
    return emit_load_imm32(emitter, dst, value);
  }

  uint64_t u_value = uint64_t(value);
  uint64_t hi = u_value >> 32;
  uint32_t lo = uint32_t(u_value);

  if (hi > 0x7FFFFFFFu) {
    return make_error(Error::kInvalidImmediate);
  }

  Gp tmp = native_gp(emitter, Gp::kIdT1);

  ASMJIT_PROPAGATE(emit_load_imm32(emitter, dst, int64_t(hi)));
  ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSlli, dst, dst, Imm(32)));

  ASMJIT_PROPAGATE(emit_load_imm32(emitter, tmp, int64_t(lo)));
  ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSlli, tmp, tmp, Imm(32)));
  ASMJIT_PROPAGATE(emitter->emit(Inst::kIdSrli, tmp, tmp, Imm(32)));
  ASMJIT_PROPAGATE(emitter->emit(Inst::kIdOr, dst, dst, tmp));

  return Error::kOk;
}

// riscv::RACFGBuilder
// ===================

class RACFGBuilder : public RACFGBuilderT<RACFGBuilder> {
public:
  Arch _arch;

  inline RACFGBuilder(RISCRAPass& pass) noexcept
    : RACFGBuilderT<RACFGBuilder>(pass),
      _arch(pass.cc().arch()) {}

  [[nodiscard]]
  inline Compiler& cc() const noexcept { return static_cast<Compiler&>(_cc); }

  [[nodiscard]]
  Error on_instruction(InstNode* inst, InstControlFlow& control_type, RAInstBuilder& ib);

  [[nodiscard]]
  Error on_before_invoke(InvokeNode* invoke_node);

  [[nodiscard]]
  Error on_invoke(InvokeNode* invoke_node, RAInstBuilder& ib);

  [[nodiscard]]
  Error move_imm_to_reg_arg(InvokeNode* invoke_node, const FuncValue& arg, const Imm& imm_, Out<Reg> out);

  [[nodiscard]]
  Error move_imm_to_stack_arg(InvokeNode* invoke_node, const FuncValue& arg, const Imm& imm_);

  [[nodiscard]]
  Error move_reg_to_stack_arg(InvokeNode* invoke_node, const FuncValue& arg, const Reg& reg);

  [[nodiscard]]
  Error on_before_ret(FuncRetNode* func_ret);

  [[nodiscard]]
  Error on_ret(FuncRetNode* func_ret, RAInstBuilder& ib);
};

// riscv::RACFGBuilder - OnInst
// ============================

static InstControlFlow get_control_flow_type(InstNode* inst) noexcept {
  InstId inst_id = inst->real_id();
  Span<const Operand> operands = inst->operands();

  switch (inst_id) {
    case Inst::kIdJal:
    case Inst::kIdJalr: {
      // `jal ra, ...` and `jalr ra, ...` are calls, otherwise it's a jump.
      if (!operands.is_empty() && operands[0].is_reg()) {
        if (operands[0].as<Reg>().id() == Gp::kIdLr) {
          return InstControlFlow::kCall;
        }
      }
      return InstControlFlow::kJump;
    }

    case Inst::kIdBeq:
    case Inst::kIdBne:
    case Inst::kIdBlt:
    case Inst::kIdBge:
    case Inst::kIdBltu:
    case Inst::kIdBgeu:
      return InstControlFlow::kBranch;

    default:
      return InstControlFlow::kRegular;
  }
}

Error RACFGBuilder::on_instruction(InstNode* inst, InstControlFlow& control_type, RAInstBuilder& ib) {
  InstRWInfo rw_info;

  if (Inst::is_defined_id(inst->real_id())) {
    Span<const Operand> operands = inst->operands();

    ASMJIT_PROPAGATE(InstInternal::query_rw_info(inst->base_inst(), operands.data(), operands.size(), &rw_info));

    ib.add_inst_rw_flags(rw_info.inst_flags());

    if (!operands.is_empty()) {
      for (size_t i = 0u; i < operands.size(); i++) {
        const Operand& op = operands[i];
        const OpRWInfo& op_rw_info = rw_info.operand(i);

        if (op.is_reg()) {
          // Register Operand
          // ----------------
          const Reg& reg = op.as<Reg>();

          RATiedFlags flags = ra_reg_rw_flags(op_rw_info.op_flags());
          uint32_t virt_index = Operand::virt_id_to_index(reg.id());

          if (virt_index < Operand::kVirtIdCount) {
            RAWorkReg* work_reg;
            ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, virt_index));

            // Use RW instead of Write in case that not the whole register is overwritten. This is important for
            // liveness as we cannot kill a register that will be used.
            if ((flags & RATiedFlags::kRW) == RATiedFlags::kWrite) {
              if (work_reg->reg_byte_mask() & ~(op_rw_info.write_byte_mask() | op_rw_info.extend_byte_mask())) {
                // Not write-only operation.
                flags = (flags & ~RATiedFlags::kOut) | (RATiedFlags::kRead | RATiedFlags::kUse);
              }
            }

            RegGroup group = work_reg->group();

            RegMask use_regs = _pass._available_regs[group];
            RegMask out_regs = use_regs;

            uint32_t use_id = Reg::kIdBad;
            uint32_t out_id = Reg::kIdBad;

            uint32_t use_rewrite_mask = 0;
            uint32_t out_rewrite_mask = 0;

            if (axl::test(flags, RATiedFlags::kUse)) {
              use_rewrite_mask = axl::bit_mask<uint32_t>(inst->_get_rewrite_index(&reg._base_id));
              if (op_rw_info.has_op_flag(OpRWFlags::kRegPhysId)) {
                use_id = op_rw_info.phys_id();
                flags |= RATiedFlags::kUseFixed;
              }
            }
            else {
              out_rewrite_mask = axl::bit_mask<uint32_t>(inst->_get_rewrite_index(&reg._base_id));
              if (op_rw_info.has_op_flag(OpRWFlags::kRegPhysId)) {
                out_id = op_rw_info.phys_id();
                flags |= RATiedFlags::kOutFixed;
              }
            }

            ASMJIT_PROPAGATE(ib.add(work_reg, flags, use_regs, use_id, use_rewrite_mask, out_regs, out_id, out_rewrite_mask, op_rw_info.rm_size()));
          }
        }
        else if (op.is_mem()) {
          // Memory Operand
          // --------------
          const Mem& mem = op.as<Mem>();

          if (mem.is_reg_home()) {
            RAWorkReg* work_reg;
            ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, Operand::virt_id_to_index(mem.base_id())));
            if (ASMJIT_UNLIKELY(!_pass.get_or_create_stack_slot(work_reg))) {
              return make_error(Error::kOutOfMemory);
            }
          }
          else if (mem.has_base_reg()) {
            uint32_t virt_index = Operand::virt_id_to_index(mem.base_id());
            if (virt_index < Operand::kVirtIdCount) {
              RAWorkReg* work_reg;
              ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, virt_index));

              RATiedFlags flags = ra_mem_base_rw_flags(op_rw_info.op_flags());
              RegGroup group = work_reg->group();
              RegMask allocable = _pass._available_regs[group];

              const uint32_t use_id = Reg::kIdBad;
              const uint32_t out_id = Reg::kIdBad;

              uint32_t use_rewrite_mask = 0;
              uint32_t out_rewrite_mask = 0;

              if (axl::test(flags, RATiedFlags::kUse)) {
                use_rewrite_mask = axl::bit_mask<uint32_t>(inst->_get_rewrite_index(&mem._base_id));
              }
              else {
                out_rewrite_mask = axl::bit_mask<uint32_t>(inst->_get_rewrite_index(&mem._base_id));
              }

              ASMJIT_PROPAGATE(ib.add(work_reg, flags, allocable, use_id, use_rewrite_mask, allocable, out_id, out_rewrite_mask));
            }
          }
        }
      }
    }

    control_type = get_control_flow_type(inst);
  }

  return Error::kOk;
}

// riscv::RACFGBuilder - OnInvoke
// ==============================

Error RACFGBuilder::on_before_invoke(InvokeNode* invoke_node) {
  const FuncDetail& fd = invoke_node->detail();
  uint32_t arg_count = invoke_node->arg_count();

  BaseEmitter* emitter = &cc();

  // Target operand is stored at index 0 - it's either a label (direct call), a register (indirect call),
  // or an immediate (absolute address).
  Operand target = invoke_node->op(0);
  Reg call_target;
  bool is_indirect = false;

  if (target.is_reg()) {
    call_target = target.as<Reg>();
    is_indirect = true;
  }
  else if (target.is_imm()) {
    ASMJIT_PROPAGATE(cc()._new_reg(Out(call_target), native_int_type(emitter), "call_target"));
  }

  cc().set_cursor(invoke_node->prev());

  // Materialize an immediate target into a register - `jal` cannot address the whole 64-bit address space.
  if (target.is_imm()) {
    ASMJIT_PROPAGATE(emit_load_imm(emitter, call_target.as<Gp>(), target.as<Imm>().value()));
  }

  for (uint32_t arg_index = 0; arg_index < arg_count; arg_index++) {
    const FuncValuePack& arg_pack = fd.arg_pack(arg_index);
    for (uint32_t value_index = 0; value_index < Globals::kMaxValuePack; value_index++) {
      if (!arg_pack[value_index]) {
        break;
      }

      const FuncValue& arg = arg_pack[value_index];
      const Operand& op = invoke_node->arg(arg_index, value_index);

      if (op.is_none()) {
        continue;
      }

      if (op.is_reg()) {
        const Reg& reg = op.as<Reg>();
        RAWorkReg* work_reg;
        ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, Operand::virt_id_to_index(reg.id())));

        if (arg.is_reg()) {
          RegGroup reg_group = work_reg->group();
          RegGroup arg_group = RegUtils::group_of(arg.reg_type());

          if (reg_group != arg_group) {
            return make_error(Error::kInvalidAssignment);
          }
        }
        else {
          ASMJIT_PROPAGATE(move_reg_to_stack_arg(invoke_node, arg, reg));
        }
      }
      else if (op.is_imm()) {
        if (arg.is_reg()) {
          Reg reg;
          ASMJIT_PROPAGATE(move_imm_to_reg_arg(invoke_node, arg, op.as<Imm>(), Out(reg)));
          invoke_node->_args[arg_index][value_index] = reg;
        }
        else {
          ASMJIT_PROPAGATE(move_imm_to_stack_arg(invoke_node, arg, op.as<Imm>()));
        }
      }
    }
  }

  cc().set_cursor(invoke_node);

  if (fd.has_ret()) {
    for (uint32_t value_index = 0; value_index < Globals::kMaxValuePack; value_index++) {
      const FuncValue& ret = fd.ret(value_index);
      if (!ret) {
        break;
      }

      const Operand& op = invoke_node->ret(value_index);
      if (op.is_reg()) {
        const Reg& reg = op.as<Reg>();
        RAWorkReg* work_reg;
        ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, Operand::virt_id_to_index(reg.id())));

        if (ret.is_reg()) {
          RegGroup reg_group = work_reg->group();
          RegGroup ret_group = RegUtils::group_of(ret.reg_type());

          if (reg_group != ret_group) {
            return make_error(Error::kInvalidAssignment);
          }
        }
      }
    }
  }

  // Restructure operands so they match `jal` / `jalr`:
  //   - direct call (label): `jal ra, label`
  //   - indirect call (reg): `jalr ra, reg, 0`
  Gp link_reg = native_gp(emitter, Gp::kIdLr);

  if (is_indirect || target.is_imm()) {
    invoke_node->set_inst_id(Inst::kIdJalr);
    invoke_node->set_op_count(3);
    invoke_node->set_op(0, link_reg);
    invoke_node->set_op(1, call_target.as<Gp>());
    invoke_node->set_op(2, Imm(0));
  }
  else {
    invoke_node->set_inst_id(Inst::kIdJal);
    invoke_node->set_op_count(2);
    invoke_node->set_op(0, link_reg);
    invoke_node->set_op(1, target);
  }

  // This block has function call(s).
  _cur_block->add_flags(RABlockFlags::kHasFuncCalls);
  _pass.func()->frame().add_attributes(FuncAttributes::kHasFuncCalls);
  _pass.func()->frame().update_call_stack_size(fd.arg_stack_size());

  return Error::kOk;
}

Error RACFGBuilder::on_invoke(InvokeNode* invoke_node, RAInstBuilder& ib) {
  uint32_t arg_count = invoke_node->arg_count();
  const FuncDetail& fd = invoke_node->detail();

  for (uint32_t arg_index = 0; arg_index < arg_count; arg_index++) {
    const FuncValuePack& arg_pack = fd.arg_pack(arg_index);
    for (uint32_t value_index = 0; value_index < Globals::kMaxValuePack; value_index++) {
      if (!arg_pack[value_index]) {
        continue;
      }

      const FuncValue& arg = arg_pack[value_index];
      const Operand& op = invoke_node->arg(arg_index, value_index);

      if (op.is_none()) {
        continue;
      }

      if (op.is_reg()) {
        const Reg& reg = op.as<Reg>();
        RAWorkReg* work_reg;
        ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, Operand::virt_id_to_index(reg.id())));

        if (arg.is_indirect()) {
          RegGroup reg_group = work_reg->group();
          if (reg_group != RegGroup::kGp) {
            return make_error(Error::kInvalidState);
          }
          ASMJIT_PROPAGATE(ib.add_call_arg(work_reg, arg.reg_id()));
        }
        else if (arg.is_reg()) {
          RegGroup reg_group = work_reg->group();
          RegGroup arg_group = RegUtils::group_of(arg.reg_type());

          if (reg_group == arg_group) {
            ASMJIT_PROPAGATE(ib.add_call_arg(work_reg, arg.reg_id()));
          }
        }
      }
    }
  }

  for (uint32_t ret_index = 0; ret_index < Globals::kMaxValuePack; ret_index++) {
    const FuncValue& ret = fd.ret(ret_index);
    if (!ret) {
      break;
    }

    const Operand& op = invoke_node->ret(ret_index);
    if (op.is_reg()) {
      const Reg& reg = op.as<Reg>();
      RAWorkReg* work_reg;
      ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, Operand::virt_id_to_index(reg.id())));

      if (ret.is_reg()) {
        RegGroup reg_group = work_reg->group();
        RegGroup ret_group = RegUtils::group_of(ret.reg_type());

        if (reg_group == ret_group) {
          ASMJIT_PROPAGATE(ib.add_call_ret(work_reg, ret.reg_id()));
        }
      }
      else {
        return make_error(Error::kInvalidAssignment);
      }
    }
  }

  // Setup clobbered registers.
  ib._clobbered[0] = axl::trailing_bits_run<RegMask>(_pass._phys_reg_count.get(RegGroup(0))) & ~fd.preserved_regs(RegGroup(0));
  ib._clobbered[1] = axl::trailing_bits_run<RegMask>(_pass._phys_reg_count.get(RegGroup(1))) & ~fd.preserved_regs(RegGroup(1));
  ib._clobbered[2] = axl::trailing_bits_run<RegMask>(_pass._phys_reg_count.get(RegGroup(2))) & ~fd.preserved_regs(RegGroup(2));
  ib._clobbered[3] = axl::trailing_bits_run<RegMask>(_pass._phys_reg_count.get(RegGroup(3))) & ~fd.preserved_regs(RegGroup(3));

  return Error::kOk;
}

// riscv::RACFGBuilder - MoveImmToRegArg
// =====================================

Error RACFGBuilder::move_imm_to_reg_arg(InvokeNode* invoke_node, const FuncValue& arg, const Imm& imm_, Out<Reg> out) {
  axl::maybe_unused(invoke_node);
  ASMJIT_ASSERT(arg.is_reg());

  Imm imm(imm_);
  BaseEmitter* emitter = &cc();

  switch (arg.type_id()) {
    case TypeId::kInt8  : imm.sign_extend_int8(); break;
    case TypeId::kUInt8 : imm.zero_extend_uint8(); break;
    case TypeId::kInt16 : imm.sign_extend_int16(); break;
    case TypeId::kUInt16: imm.zero_extend_uint16(); break;
    case TypeId::kInt32 : imm.sign_extend_int32(); break;
    case TypeId::kUInt32: imm.zero_extend_uint32(); break;
    case TypeId::kInt64 : break;
    case TypeId::kUInt64: break;

    default:
      return make_error(Error::kInvalidAssignment);
  }

  TypeId type_id = native_int_type(emitter);

  ASMJIT_PROPAGATE(cc()._new_reg(out, type_id, nullptr));
  cc().virt_reg_by_id(out->id())->set_weight(BaseRAPass::kCallArgWeight);

  return emit_load_imm(emitter, out->as<Gp>(), imm.value());
}

// riscv::RACFGBuilder - MoveImmToStackArg
// ======================================

Error RACFGBuilder::move_imm_to_stack_arg(InvokeNode* invoke_node, const FuncValue& arg, const Imm& imm_) {
  Reg reg;

  ASMJIT_PROPAGATE(move_imm_to_reg_arg(invoke_node, arg, imm_, Out(reg)));
  ASMJIT_PROPAGATE(move_reg_to_stack_arg(invoke_node, arg, reg));

  return Error::kOk;
}

// riscv::RACFGBuilder - MoveRegToStackArg
// ======================================

Error RACFGBuilder::move_reg_to_stack_arg(InvokeNode* invoke_node, const FuncValue& arg, const Reg& reg) {
  axl::maybe_unused(invoke_node);

  if (!reg.is_gp()) {
    return make_error(Error::kInvalidState);
  }

  Mem stack_ptr = ptr(_pass._sp.as<Gp>(), arg.stack_offset());
  InstId store_inst = _pass.cc().environment().is_32bit() ? Inst::kIdSw : Inst::kIdSd;

  return cc().emit(store_inst, reg.as<Gp>(), stack_ptr);
}

// riscv::RACFGBuilder - OnReg
// ===========================

Error RACFGBuilder::on_before_ret(FuncRetNode* func_ret) {
  axl::maybe_unused(func_ret);
  return Error::kOk;
}

Error RACFGBuilder::on_ret(FuncRetNode* func_ret, RAInstBuilder& ib) {
  const FuncDetail& func_detail = _pass.func()->detail();
  Span<const Operand> operands = func_ret->operands();

  for (size_t i = 0; i < operands.size(); i++) {
    const Operand& op = operands[i];
    if (op.is_none()) {
      continue;
    }

    const FuncValue& ret = func_detail.ret(i);
    if (ASMJIT_UNLIKELY(!ret.is_reg())) {
      return make_error(Error::kInvalidAssignment);
    }

    if (op.is_reg()) {
      // Register return value.
      const Reg& reg = op.as<Reg>();
      uint32_t virt_index = Operand::virt_id_to_index(reg.id());

      if (virt_index < Operand::kVirtIdCount) {
        RAWorkReg* work_reg;
        ASMJIT_PROPAGATE(_pass.virt_index_as_work_reg(&work_reg, virt_index));

        RegGroup group = work_reg->group();
        RegMask allocable = _pass._available_regs[group];
        ASMJIT_PROPAGATE(ib.add(work_reg, RATiedFlags::kUse | RATiedFlags::kRead, allocable, ret.reg_id(), 0, 0, Reg::kIdBad, 0));
      }
    }
    else {
      return make_error(Error::kInvalidAssignment);
    }
  }

  return Error::kOk;
}

// riscv::RISCRAPass - Construction & Destruction
// =============================================

RISCRAPass::RISCRAPass(BaseCompiler& cc) noexcept
  : BaseRAPass(cc) { _emit_helper_ptr = &_emit_helper; }
RISCRAPass::~RISCRAPass() noexcept {}

// riscv::RISCRAPass - OnInit / OnDone
// ==================================

void RISCRAPass::on_init() noexcept {
  Arch arch = cc().arch();

  _emit_helper.reset(&_cb);
  _arch_traits = &ArchTraits::by_arch(arch);
  _phys_reg_count.set(RegGroup::kGp, 32);
  _phys_reg_count.set(RegGroup::kVec, 0);
  _phys_reg_count.set(RegGroup::kMask, 0);
  _phys_reg_count.set(RegGroup::kExtra, 0);
  _build_phys_index();

  _available_regs[RegGroup::kGp] = axl::trailing_bits_run<uint32_t>(_phys_reg_count.get(RegGroup::kGp));
  _available_regs[RegGroup::kVec] = axl::trailing_bits_run<uint32_t>(_phys_reg_count.get(RegGroup::kVec));
  _available_regs[RegGroup::kMask] = axl::trailing_bits_run<uint32_t>(_phys_reg_count.get(RegGroup::kMask));
  _available_regs[RegGroup::kExtra] = axl::trailing_bits_run<uint32_t>(_phys_reg_count.get(RegGroup::kExtra));

  // Registers used as scratch by the prolog/epilog writer and by the RA itself.
  _scratch_reg_indexes[0] = uint8_t(Gp::kIdT2);
  _scratch_reg_indexes[1] = uint8_t(Gp::kIdT3);

  const FuncFrame& frame = _func->frame();

  // Zero, link register, stack pointer, global pointer, thread pointer, and two scratch
  // registers are never allocated.
  make_unavailable(RegGroup::kGp, Gp::kIdZero);
  make_unavailable(RegGroup::kGp, Gp::kIdLr);
  make_unavailable(RegGroup::kGp, Gp::kIdSp);
  make_unavailable(RegGroup::kGp, Gp::kIdGp);
  make_unavailable(RegGroup::kGp, Gp::kIdTp);
  make_unavailable(RegGroup::kGp, Gp::kIdT0);
  make_unavailable(RegGroup::kGp, Gp::kIdT1);

  if (frame.has_preserved_fp()) {
    make_unavailable(RegGroup::kGp, Gp::kIdFp);
  }

  make_unavailable(frame._unavailable_regs);

  _sp = sp;
  _fp = fp;
}

void RISCRAPass::on_done() noexcept {}

// riscv::RISCRAPass - BuildCFG
// ============================

Error RISCRAPass::build_cfg_nodes() {
  return RACFGBuilder(*this).run();
}

// riscv::RISCRAPass - Rewrite
// ===========================

ASMJIT_FAVOR_SPEED Error RISCRAPass::rewrite() {
  const size_t virt_count = cc()._virt_regs.size();
  return rewrite_iterate([&](BaseNode* node, BaseNode* stop, RABlock* block) -> Error {
    while (node != stop) {
      BaseNode* next = node->next();

      if (node->is_inst()) {
        InstNode* inst = node->as<InstNode>();
        RAInst* ra_inst = node->pass_data<RAInst>();

        Span<Operand> operands = inst->operands();

        // Rewrite virtual registers into physical registers.
        if (ra_inst) {
          // This data is allocated by Arena passed to `run_on_function()`, which will be reset after the RA pass
          // finishes. So reset this data to prevent having a dead pointer after the RA pass is complete.
          node->reset_pass_data();

          // If the instruction contains pass data (ra_inst) then it was a subject for register allocation and must be
          // rewritten to use physical regs.
          const RATiedReg* tied_regs = ra_inst->tied_regs();
          uint32_t tied_count = ra_inst->tied_count();

          for (uint32_t i = 0; i < tied_count; i++) {
            const RATiedReg& tied_reg = tied_regs[i];

            axl::BitWordIterator<uint32_t> use_it(tied_reg.use_rewrite_mask());
            if (use_it.has_next()) {
              uint32_t use_id = tied_reg.use_id();
              do {
                inst->_rewrite_id_at_index(use_it.next(), use_id);
              } while (use_it.has_next());
            }

            axl::BitWordIterator<uint32_t> out_it(tied_reg.out_rewrite_mask());
            if (out_it.has_next()) {
              uint32_t out_id = tied_reg.out_id();
              do {
                inst->_rewrite_id_at_index(out_it.next(), out_id);
              } while (out_it.has_next());
            }
          }

          if (ASMJIT_UNLIKELY(node->type() != NodeType::kInst)) {
            // FuncRet terminates the flow, it must either be removed if the exit
            // label is next to it (optimization) or patched to an architecture
            // dependent jump instruction that jumps to the function's exit before
            // the epilog.
            if (node->type() == NodeType::kFuncRet) {
              if (!is_next_to(node, _func->exit_node())) {
                cc().set_cursor(node->prev());
                ASMJIT_PROPAGATE(emit_jump(_func->exit_node()->label()));
              }

              BaseNode* prev = node->prev();
              cc().remove_node(node);

              if (block) {
                block->set_last(prev);
              }
            }
          }
        }

        // Rewrite stack slot addresses.
        for (Operand& op : operands) {
          if (op.is_mem()) {
            BaseMem& mem = op.as<BaseMem>();
            if (mem.is_reg_home()) {
              uint32_t virt_index = Operand::virt_id_to_index(mem.base_id());
              if (ASMJIT_UNLIKELY(virt_index >= virt_count)) {
                return make_error(Error::kInvalidVirtId);
              }

              VirtReg* virt_reg = cc().virt_reg_by_index(virt_index);
              RAWorkReg* work_reg = virt_reg->work_reg();
              ASMJIT_ASSERT(work_reg != nullptr);

              RAStackSlot* slot = work_reg->stack_slot();
              int32_t offset = slot->offset();

              mem._set_base(_sp.reg_type(), slot->base_reg_id());
              mem.clear_reg_home();
              mem.add_offset_lo32(offset);
            }
          }
        }
      }

      node = next;
    }

    return Error::kOk;
  });
}

// riscv::RISCRAPass - Prolog & Epilog
// ==================================

Error RISCRAPass::update_stack_frame() noexcept {
  if (_func->frame().has_func_calls()) {
    _func->frame().add_dirty_regs(RegGroup::kGp, axl::bit_mask<RegMask>(Gp::kIdLr));
  }

  return BaseRAPass::update_stack_frame();
}

// riscv::RISCRAPass - OnEmit
// ==========================

Error RISCRAPass::emit_move(RAWorkReg* w_reg, uint32_t dst_phys_id, uint32_t src_phys_id) {
  Reg dst(w_reg->signature(), dst_phys_id);
  Reg src(w_reg->signature(), src_phys_id);

  const char* comment = nullptr;

#ifndef ASMJIT_NO_LOGGING
  if (has_diagnostic_option(DiagnosticOptions::kRAAnnotate)) {
    _tmp_string.clear();
    Formatter::format_virt_reg_name_with_prefix(_tmp_string, "<MOVE> ", 7u, w_reg->virt_reg());
    comment = _tmp_string.data();
  }
#endif

  return _emit_helper.emit_reg_move(dst, src, w_reg->type_id(), comment);
}

Error RISCRAPass::emit_swap(RAWorkReg* a_reg, uint32_t a_phys_id, RAWorkReg* b_reg, uint32_t b_phys_id) {
  axl::maybe_unused(a_reg, a_phys_id, b_reg, b_phys_id);
  return make_error(Error::kInvalidState);
}

Error RISCRAPass::emit_load(RAWorkReg* w_reg, uint32_t dst_phys_id) {
  Reg dst_reg(w_reg->signature(), dst_phys_id);
  BaseMem src_mem(work_reg_as_mem(w_reg));

  const char* comment = nullptr;

#ifndef ASMJIT_NO_LOGGING
  if (has_diagnostic_option(DiagnosticOptions::kRAAnnotate)) {
    _tmp_string.clear();
    Formatter::format_virt_reg_name_with_prefix(_tmp_string, "<LOAD> ", 7u, w_reg->virt_reg());
    comment = _tmp_string.data();
  }
#endif

  return _emit_helper.emit_reg_move(dst_reg, src_mem, w_reg->type_id(), comment);
}

Error RISCRAPass::emit_save(RAWorkReg* w_reg, uint32_t src_phys_id) {
  BaseMem dst_mem(work_reg_as_mem(w_reg));
  Reg src_reg(w_reg->signature(), src_phys_id);

  const char* comment = nullptr;

#ifndef ASMJIT_NO_LOGGING
  if (has_diagnostic_option(DiagnosticOptions::kRAAnnotate)) {
    _tmp_string.clear();
    Formatter::format_virt_reg_name_with_prefix(_tmp_string, "<SAVE> ", 7u, w_reg->virt_reg());
    comment = _tmp_string.data();
  }
#endif

  return _emit_helper.emit_reg_move(dst_mem, src_reg, w_reg->type_id(), comment);
}

Error RISCRAPass::emit_jump(const Label& label) {
  return cc().j(label);
}

Error RISCRAPass::emit_pre_call(InvokeNode* invoke_node) {
  axl::maybe_unused(invoke_node);
  return Error::kOk;
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV && !ASMJIT_NO_COMPILER
