// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_INST_DB_H_INCLUDED
#define ASMJIT_RISCV_RISCV_INST_DB_H_INCLUDED

#include <asmjit/riscv/riscv_globals.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \addtogroup asmjit_riscv
//! \{

//! Instruction database (RISC-V).
namespace InstDB {

//! Instruction encoding type.
enum Encoding : uint8_t {
  kEncodingNone,
  kEncodingR,
  kEncodingI,
  kEncodingShift,
  kEncodingS,
  kEncodingB,
  kEncodingU,
  kEncodingJ,
  kEncodingFixed,
  kEncodingFence
};

//! Instruction flags.
enum InstFlags : uint32_t {
  kInstFlagRV64Only = 0x01u,
  kInstFlagMemRead = 0x02u,
  kInstFlagMemWrite = 0x04u
};

//! Instruction information (RISC-V).
struct InstInfo {
  uint32_t _opcode;
  uint8_t _encoding;
  uint8_t _flags;
  uint16_t _reserved;

  [[nodiscard]] ASMJIT_INLINE_NODEBUG uint32_t opcode() const noexcept { return _opcode; }
  [[nodiscard]] ASMJIT_INLINE_NODEBUG Encoding encoding() const noexcept { return Encoding(_encoding); }
  [[nodiscard]] ASMJIT_INLINE_NODEBUG uint32_t flags() const noexcept { return _flags; }
  [[nodiscard]] ASMJIT_INLINE_NODEBUG bool has_flag(uint32_t flag) const noexcept { return (_flags & flag) != 0; }
};

ASMJIT_VARAPI const InstInfo _inst_info_table[];

[[nodiscard]]
static ASMJIT_INLINE const InstInfo& inst_info_by_id(InstId inst_id) noexcept {
  inst_id &= uint32_t(InstIdParts::kRealId);
  ASMJIT_ASSERT(Inst::is_defined_id(inst_id));
  return _inst_info_table[inst_id];
}

} // {InstDB}

//! \}

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_INST_DB_H_INCLUDED
