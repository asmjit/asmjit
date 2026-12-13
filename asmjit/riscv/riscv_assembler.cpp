// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/core/code_writer_p.h>
#include <asmjit/core/emitter_utils_p.h>
#include <asmjit/core/formatter.h>
#include <asmjit/core/logger.h>
#include <asmjit/core/misc_p.h>
#include <asmjit/riscv/riscv_assembler.h>
#include <asmjit/riscv/riscv_emit_helper_p.h>
#include <asmjit/riscv/riscv_inst_db_p.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

static Error validate_gp(const Operand_& op, RegType native_type) noexcept {
  if (!op.is_reg()) {
    return make_error(Error::kInvalidInstruction);
  }

  const Reg& reg = op.as<Reg>();
  if (!reg.is_gp() || reg.reg_type() != native_type) {
    return make_error(Error::kInvalidRegType);
  }

  if (reg.id() > 31) {
    return make_error(Error::kInvalidPhysId);
  }

  return Error::kOk;
}

static Error validate_mem(const Operand_& op, RegType native_type) noexcept {
  if (!op.is_mem()) {
    return make_error(Error::kInvalidInstruction);
  }

  const Mem& mem = op.as<Mem>();
  if (!mem.has_base_reg() || mem.has_index()) {
    return make_error(Error::kInvalidAddress);
  }

  if (mem.base_type() != native_type) {
    return make_error(Error::kInvalidRegType);
  }

  if (mem.base_id() > 31) {
    return make_error(Error::kInvalidPhysId);
  }

  if (!EmitterUtils::is_encodable_offset_64(mem.offset(), 12)) {
    return make_error(Error::kInvalidDisplacement);
  }

  return Error::kOk;
}

Assembler::Assembler(CodeHolder* code) noexcept : BaseAssembler() {
  _arch_mask = (uint64_t(1) << uint32_t(Arch::kRISCV32)) |
               (uint64_t(1) << uint32_t(Arch::kRISCV64));
  init_emitter_funcs(this);

  if (code) {
    code->attach(this);
  }
}

Assembler::~Assembler() noexcept {}

Error Assembler::_emit(InstId inst_id, const Operand_& o0, const Operand_& o1, const Operand_& o2, const Operand_* op_ext) {
  Error err = Error::kOk;
  CodeWriter writer(this);
  InstOptions options = inst_options() | forced_inst_options();
  InstId real_id = inst_id & uint32_t(InstIdParts::kRealId);
  RegType native_type = _environment.is_32bit() ? RegType::kGp32 : RegType::kGp64;
  const InstDB::InstInfo* inst_info = nullptr;
  const Operand_* rel_op = nullptr;
  OffsetFormat offset_format {};
  uint32_t opcode = 0;
  int64_t displacement = 0;

  if (ASMJIT_UNLIKELY(!_code)) {
    return report_error(make_error(Error::kNotInitialized));
  }

  if (ASMJIT_UNLIKELY(real_id == Inst::kIdNone || real_id >= Inst::_kIdCount)) {
    real_id = Inst::kIdNone;
    goto InvalidInstruction;
  }

  for (uint32_t i = 0; i < 3; i++) {
    if (!op_ext[i].is_none()) {
      goto InvalidInstruction;
    }
  }

  err = writer.ensure_space(this, 4);
  if (ASMJIT_UNLIKELY(err != Error::kOk)) {
    goto Failed;
  }

#ifndef ASMJIT_NO_INTROSPECTION
  if (has_diagnostic_option(DiagnosticOptions::kValidateAssembler)) {
    Operand_ op_array[Globals::kMaxOpCount];
    EmitterUtils::op_array_from_emit_args(op_array, o0, o1, o2, op_ext);
    err = _funcs.validate(BaseInst(real_id, options, _extra_reg), op_array, Globals::kMaxOpCount, ValidationFlags::kNone);
    if (ASMJIT_UNLIKELY(err != Error::kOk)) {
      goto Failed;
    }
  }
#endif

  inst_info = &InstDB::_inst_info_table[real_id];
  if (inst_info->has_flag(InstDB::kInstFlagRV64Only) && _environment.is_32bit()) {
    goto InvalidInstruction;
  }

  opcode = inst_info->opcode();

#define CHECK_GP(OP)                        \
  do {                                      \
    err = validate_gp(OP, native_type);      \
    if (err != Error::kOk) goto Failed;     \
  } while (false)

#define CHECK_MEM(OP)                       \
  do {                                      \
    err = validate_mem(OP, native_type);     \
    if (err != Error::kOk) goto Failed;     \
  } while (false)

  switch (inst_info->encoding()) {
    case InstDB::kEncodingR: {
      CHECK_GP(o0);
      CHECK_GP(o1);
      CHECK_GP(o2);
      opcode |= o0.id() << 7;
      opcode |= o1.id() << 15;
      opcode |= o2.id() << 20;
      break;
    }

    case InstDB::kEncodingI: {
      if (inst_info->has_flag(InstDB::kInstFlagMemRead)) {
        if (!o2.is_none()) {
          goto InvalidInstruction;
        }

        CHECK_GP(o0);
        CHECK_MEM(o1);
        const Mem& mem = o1.as<Mem>();
        uint32_t imm = uint32_t(mem.offset()) & 0xFFFu;
        opcode |= o0.id() << 7;
        opcode |= mem.base_id() << 15;
        opcode |= imm << 20;
        break;
      }

      CHECK_GP(o0);
      CHECK_GP(o1);
      if (!o2.is_imm()) {
        goto InvalidInstruction;
      }

      int64_t imm = o2.as<Imm>().value();
      if (!EmitterUtils::is_encodable_offset_64(imm, 12)) {
        goto InvalidImmediate;
      }

      opcode |= o0.id() << 7;
      opcode |= o1.id() << 15;
      opcode |= (uint32_t(imm) & 0xFFFu) << 20;
      break;
    }

    case InstDB::kEncodingShift: {
      CHECK_GP(o0);
      CHECK_GP(o1);
      if (!o2.is_imm()) {
        goto InvalidInstruction;
      }

      int64_t imm = o2.as<Imm>().value();
      uint32_t max_shift = inst_info->has_flag(InstDB::kInstFlagRV64Only) ? 31u : (_environment.is_64bit() ? 63u : 31u);
      if (uint64_t(imm) > max_shift) {
        goto InvalidImmediate;
      }

      opcode |= o0.id() << 7;
      opcode |= o1.id() << 15;
      opcode |= uint32_t(imm) << 20;
      break;
    }

    case InstDB::kEncodingS: {
      if (!o2.is_none()) {
        goto InvalidInstruction;
      }

      CHECK_GP(o0);
      CHECK_MEM(o1);
      const Mem& mem = o1.as<Mem>();
      uint32_t imm = uint32_t(mem.offset()) & 0xFFFu;
      opcode |= (imm & 0x1Fu) << 7;
      opcode |= mem.base_id() << 15;
      opcode |= o0.id() << 20;
      opcode |= (imm & 0xFE0u) << 20;
      break;
    }

    case InstDB::kEncodingB: {
      CHECK_GP(o0);
      CHECK_GP(o1);
      if (!o2.is_label() && !o2.is_imm()) {
        goto InvalidInstruction;
      }

      opcode |= o0.id() << 15;
      opcode |= o1.id() << 20;
      offset_format.reset_to_imm_value(OffsetType::kRISCV_B, 4, 0, 12, 1);
      rel_op = &o2;
      goto EmitRelative;
    }

    case InstDB::kEncodingU: {
      CHECK_GP(o0);
      if (!o1.is_imm() || !o2.is_none()) {
        goto InvalidInstruction;
      }

      int64_t imm = o1.as<Imm>().value();
      if (imm < -524288 || imm > 0xFFFFF) {
        goto InvalidImmediate;
      }

      opcode |= o0.id() << 7;
      opcode |= (uint32_t(imm) & 0xFFFFFu) << 12;
      break;
    }

    case InstDB::kEncodingJ: {
      CHECK_GP(o0);
      if ((!o1.is_label() && !o1.is_imm()) || !o2.is_none()) {
        goto InvalidInstruction;
      }

      opcode |= o0.id() << 7;
      offset_format.reset_to_imm_value(OffsetType::kRISCV_J, 4, 0, 20, 1);
      rel_op = &o1;
      goto EmitRelative;
    }

    case InstDB::kEncodingFixed: {
      if (!o0.is_none() || !o1.is_none() || !o2.is_none()) {
        goto InvalidInstruction;
      }
      break;
    }

    case InstDB::kEncodingFence: {
      if (!o0.is_imm() || !o1.is_imm() || !o2.is_none()) {
        goto InvalidInstruction;
      }

      int64_t pred = o0.as<Imm>().value();
      int64_t succ = o1.as<Imm>().value();
      if (uint64_t(pred) > 15u || uint64_t(succ) > 15u) {
        goto InvalidImmediate;
      }

      opcode |= uint32_t(pred) << 24;
      opcode |= uint32_t(succ) << 20;
      break;
    }

    default:
      goto InvalidInstruction;
  }

  goto Emit;

EmitRelative:
  if (rel_op->is_label()) {
    uint32_t label_id = rel_op->as<Label>().id();
    if (ASMJIT_UNLIKELY(!_code->is_label_valid(label_id))) {
      goto InvalidLabel;
    }

    LabelEntry& le = _code->label_entry_of(label_id);
    if (le.is_bound_to(_section)) {
      displacement = int64_t(le.offset()) - int64_t(offset());
    }
    else {
      size_t code_offset = writer.offset_from(_buffer_data);
      Fixup* fixup = _code->new_fixup(le, _section->section_id(), code_offset, 0, offset_format);
      if (ASMJIT_UNLIKELY(!fixup)) {
        goto OutOfMemory;
      }
      goto Emit;
    }
  }
  else {
    uint64_t target = rel_op->as<Imm>().value_as<uint64_t>();
    size_t code_offset = writer.offset_from(_buffer_data);

    if (!EmitterUtils::is_absolute_location(_code->base_address(), _section->offset())) {
      RelocEntry* re;
      err = _code->new_reloc_entry(Out(re), RelocType::kAbsToRel);
      if (err != Error::kOk) {
        goto Failed;
      }

      re->_source_section_id = _section->section_id();
      re->_source_offset = code_offset;
      re->_format = offset_format;
      re->_payload = target + 4u;
      goto Emit;
    }

    uint64_t pc = _code->base_address() + _section->offset() + code_offset;
    displacement = int64_t(target - pc);
  }

  {
    uint32_t imm_mask;
    if (!CodeWriterUtils::encode_offset32(&imm_mask, displacement, offset_format)) {
      goto InvalidDisplacement;
    }
    opcode |= imm_mask;
  }

Emit:
  writer.emit32u_le(opcode);

#ifndef ASMJIT_NO_LOGGING
  if (_logger) {
    EmitterUtils::log_instruction_emitted(this, real_id, options, o0, o1, o2, op_ext, 0, 0, writer.cursor());
  }
#endif

  reset_state();
  writer.done(this);
  return Error::kOk;

#define ERROR_HANDLER(ERR) ERR: err = make_error(Error::k##ERR); goto Failed;
  ERROR_HANDLER(OutOfMemory)
  ERROR_HANDLER(InvalidDisplacement)
  ERROR_HANDLER(InvalidImmediate)
  ERROR_HANDLER(InvalidInstruction)
  ERROR_HANDLER(InvalidLabel)
#undef ERROR_HANDLER

#undef CHECK_GP
#undef CHECK_MEM

Failed:
#ifndef ASMJIT_NO_LOGGING
  return EmitterUtils::log_instruction_failed(this, err, real_id, options, o0, o1, o2, op_ext);
#else
  reset_state();
  return report_error(err);
#endif
}

Error Assembler::align(AlignMode align_mode, uint32_t alignment) {
  constexpr uint32_t kNopRISCV = 0x00000013u;

  if (ASMJIT_UNLIKELY(!_code)) {
    return report_error(make_error(Error::kNotInitialized));
  }

  if (ASMJIT_UNLIKELY(uint32_t(align_mode) > uint32_t(AlignMode::kMaxValue))) {
    return report_error(make_error(Error::kInvalidArgument));
  }

  if (alignment <= 1) {
    return Error::kOk;
  }

  if (ASMJIT_UNLIKELY(!axl::is_power_of_2_up_to(alignment, Globals::kMaxAlignment))) {
    return report_error(make_error(Error::kInvalidArgument));
  }

  uint32_t i = uint32_t(axl::align_up_diff<size_t>(offset(), alignment));
  if (i == 0) {
    return Error::kOk;
  }

  CodeWriter writer(this);
  ASMJIT_PROPAGATE(writer.ensure_space_with_reporting(this, i));

  switch (align_mode) {
    case AlignMode::kCode: {
      if (ASMJIT_UNLIKELY((offset() & 0x3u) || (i & 0x3u))) {
        return report_error(make_error(Error::kInvalidState));
      }

      while (i >= 4) {
        writer.emit32u_le(kNopRISCV);
        i -= 4;
      }
      break;
    }

    case AlignMode::kData:
    case AlignMode::kZero:
      writer.emit_zeros(i);
      break;
  }

  writer.done(this);

#ifndef ASMJIT_NO_LOGGING
  if (_logger) {
    StringTmp<128> sb;
    sb.append_chars(' ', _logger->indentation(FormatIndentationGroup::kCode));
    sb.append_format("align %u\n", alignment);
    _logger->log(sb);
  }
#endif

  return Error::kOk;
}

Error Assembler::on_attach(CodeHolder& code) noexcept {
  ASMJIT_PROPAGATE(Base::on_attach(code));
  _instruction_alignment = uint8_t(4);
  update_emitter_funcs(this);
  return Error::kOk;
}

Error Assembler::on_detach(CodeHolder& code) noexcept {
  return Base::on_detach(code);
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
