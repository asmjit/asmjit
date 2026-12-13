// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_LOGGING)

#include <asmjit/riscv/riscv_formatter_p.h>
#include <asmjit/riscv/riscv_globals.h>
#include <asmjit/riscv/riscv_inst_api_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)
namespace FormatterInternal {

Error format_register(String& sb, FormatFlags flags, const BaseEmitter* emitter, Arch arch, RegType reg_type, uint32_t reg_id) noexcept {
  axl::maybe_unused(flags, emitter, arch);
  if (reg_type != RegType::kGp32 && reg_type != RegType::kGp64) {
    return sb.append_format("<Reg-%u>?%u", uint32_t(reg_type), reg_id);
  }
  return sb.append_format("x%u", reg_id);
}

Error format_operand(String& sb, FormatFlags flags, const BaseEmitter* emitter, Arch arch, const Operand_& op) noexcept {
  if (op.is_reg()) {
    const Reg& reg = op.as<Reg>();
    return format_register(sb, flags, emitter, arch, reg.reg_type(), reg.id());
  }

  if (op.is_mem()) {
    const Mem& mem = op.as<Mem>();
    ASMJIT_PROPAGATE(sb.append_int(mem.offset(), 10));
    ASMJIT_PROPAGATE(sb.append('('));
    ASMJIT_PROPAGATE(format_register(sb, flags, emitter, arch, mem.base_type(), mem.base_id()));
    return sb.append(')');
  }

  if (op.is_imm()) {
    int64_t value = op.as<Imm>().value();
    if (axl::test(flags, FormatFlags::kHexImms) && uint64_t(value) > 9) {
      ASMJIT_PROPAGATE(sb.append("0x"));
      return sb.append_int(uint64_t(value), 16);
    }
    return sb.append_int(value, 10);
  }

  if (op.is_label()) {
    return Formatter::format_label(sb, flags, emitter, op.id());
  }

  return sb.append("<None>");
}

Error format_instruction(String& sb, FormatFlags flags, const BaseEmitter* emitter, Arch arch, const BaseInst& inst, Span<const Operand_> operands) noexcept {
  InstId inst_id = inst.real_id();
  if (inst_id != Inst::kIdNone && inst_id < Inst::_kIdCount) {
    ASMJIT_PROPAGATE(InstInternal::inst_id_to_string(inst_id, InstStringifyOptions::kNone, sb));
  }
  else {
    ASMJIT_PROPAGATE(sb.append_format("[InstId=#%u]", unsigned(inst_id)));
  }

  for (size_t i = 0; i < operands.size(); i++) {
    const Operand_& op = operands[i];
    if (op.is_none()) {
      break;
    }
    ASMJIT_PROPAGATE(sb.append(i == 0 ? " " : ", "));
    ASMJIT_PROPAGATE(format_operand(sb, flags, emitter, arch, op));
  }

  return Error::kOk;
}

} // {FormatterInternal}
ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV && !ASMJIT_NO_LOGGING
