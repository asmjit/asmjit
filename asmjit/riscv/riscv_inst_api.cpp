// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/core/cpu_info.h>
#include <asmjit/core/misc_p.h>
#include <asmjit/riscv/riscv_inst_api_p.h>
#include <asmjit/riscv/riscv_inst_db_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)
namespace InstInternal {

#ifndef ASMJIT_NO_TEXT
Error inst_id_to_string(InstId inst_id, InstStringifyOptions options, String& output) noexcept {
  axl::maybe_unused(options);
  uint32_t real_id = inst_id & uint32_t(InstIdParts::kRealId);
  if (ASMJIT_UNLIKELY(!Inst::is_defined_id(real_id))) {
    return make_error(Error::kInvalidInstruction);
  }
  return output.append(InstDB::_inst_name_table[real_id]);
}

InstId string_to_inst_id(const char* s, size_t len) noexcept {
  if (ASMJIT_UNLIKELY(!s)) {
    return Inst::kIdNone;
  }
  if (len == SIZE_MAX) {
    len = strlen(s);
  }

  for (uint32_t id = 1; id < Inst::_kIdCount; id++) {
    const char* name = InstDB::_inst_name_table[id];
    size_t name_len = strlen(name);
    if (name_len == len && memcmp(name, s, len) == 0) {
      return id;
    }
  }
  return Inst::kIdNone;
}
#endif

#ifndef ASMJIT_NO_INTROSPECTION
Error validate(const BaseInst& inst, const Operand_* operands, size_t op_count, ValidationFlags validation_flags) noexcept {
  axl::maybe_unused(operands, validation_flags);
  if (!Inst::is_defined_id(inst.real_id()) || inst.real_id() == Inst::kIdNone || op_count > Globals::kMaxOpCount) {
    return make_error(Error::kInvalidInstruction);
  }
  return Error::kOk;
}

Error query_rw_info(const BaseInst& inst, const Operand_* operands, size_t op_count, InstRWInfo* out) noexcept {
  uint32_t real_id = inst.real_id();
  if (ASMJIT_UNLIKELY(real_id >= Inst::_kIdCount || op_count > Globals::kMaxOpCount)) {
    return make_error(Error::kInvalidInstruction);
  }

  out->reset();
  out->_op_count = uint8_t(op_count);

  // Abstract instructions (for example `FuncRet`) don't have a real instruction
  // identifier assigned yet - their operands are processed by the RA pass itself.
  if (real_id == Inst::kIdNone) {
    return Error::kOk;
  }

  const InstDB::InstInfo& info = InstDB::_inst_info_table[real_id];
  for (size_t i = 0; i < op_count; i++) {
    const Operand_& src_op = operands[i];
    if (!src_op.is_reg_or_mem()) {
      continue;
    }

    OpRWFlags rw_flags = OpRWFlags::kNone;
    switch (info.encoding()) {
      case InstDB::kEncodingR:
      case InstDB::kEncodingB:
        rw_flags = i == 0 && info.encoding() == InstDB::kEncodingR ? OpRWFlags::kWrite : OpRWFlags::kRead;
        break;

      case InstDB::kEncodingI:
      case InstDB::kEncodingShift:
        rw_flags = i == 0 ? OpRWFlags::kWrite : OpRWFlags::kRead;
        break;

      case InstDB::kEncodingS:
        rw_flags = i == 0 ? OpRWFlags::kRead : OpRWFlags::kWrite;
        break;

      case InstDB::kEncodingU:
      case InstDB::kEncodingJ:
        rw_flags = i == 0 ? OpRWFlags::kWrite : OpRWFlags::kRead;
        break;

      default:
        break;
    }

    OpRWInfo& op = out->_operands[i];
    op._op_flags = rw_flags & ~OpRWFlags::kZExt;
    op._phys_id = Reg::kIdBad;
    op._rm_size = 0;
    op._reset_reserved();
    op._read_byte_mask = op.is_read() ? 0xFFFFFFFFFFFFFFFFu : 0;
    op._write_byte_mask = op.is_write() ? 0xFFFFFFFFFFFFFFFFu : 0;
    op._extend_byte_mask = 0;
    op._consecutive_lead_count = 0;

    if (src_op.is_mem()) {
      const Mem& mem = src_op.as<Mem>();
      if (mem.has_base_reg()) {
        op.add_op_flags(OpRWFlags::kMemBaseRead);
      }
    }
  }

  return Error::kOk;
}

Error query_features(const BaseInst& inst, const Operand_* operands, size_t op_count, CpuFeatures* out) noexcept {
  axl::maybe_unused(inst, operands, op_count, out);
  return Error::kOk;
}
#endif

} // {InstInternal}
ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
