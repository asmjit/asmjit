// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_GLOBALS_H_INCLUDED
#define ASMJIT_RISCV_RISCV_GLOBALS_H_INCLUDED

#include <asmjit/core/inst.h>

//! \namespace asmjit::riscv
//! \ingroup asmjit_riscv
//!
//! RISC-V backend (RV32 and RV64).

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \addtogroup asmjit_riscv
//! \{

//! RISC-V instruction identifiers.
namespace Inst {
  enum Id : uint32_t {
    kIdNone = 0,
    kIdAdd,
    kIdAddi,
    kIdAddiw,
    kIdAddw,
    kIdAnd,
    kIdAndi,
    kIdAuipc,
    kIdBeq,
    kIdBge,
    kIdBgeu,
    kIdBlt,
    kIdBltu,
    kIdBne,
    kIdDiv,
    kIdDivu,
    kIdDivuw,
    kIdDivw,
    kIdEbreak,
    kIdEcall,
    kIdFence,
    kIdFenceI,
    kIdJal,
    kIdJalr,
    kIdLb,
    kIdLbu,
    kIdLd,
    kIdLh,
    kIdLhu,
    kIdLui,
    kIdLw,
    kIdLwu,
    kIdMul,
    kIdMulh,
    kIdMulhsu,
    kIdMulhu,
    kIdMulw,
    kIdOr,
    kIdOri,
    kIdRem,
    kIdRemu,
    kIdRemuw,
    kIdRemw,
    kIdSb,
    kIdSd,
    kIdSh,
    kIdSll,
    kIdSlli,
    kIdSlliw,
    kIdSllw,
    kIdSlt,
    kIdSlti,
    kIdSltiu,
    kIdSltu,
    kIdSra,
    kIdSrai,
    kIdSraiw,
    kIdSraw,
    kIdSrl,
    kIdSrli,
    kIdSrliw,
    kIdSrlw,
    kIdSub,
    kIdSubw,
    kIdSw,
    kIdXor,
    kIdXori,
    _kIdCount
  };

  //! Tests whether the `inst_id` is defined (counts also Inst::kIdNone, which must be zero).
  static ASMJIT_INLINE_NODEBUG bool is_defined_id(InstId inst_id) noexcept { return (inst_id & uint32_t(InstIdParts::kRealId)) < _kIdCount; }
}

//! \}

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_GLOBALS_H_INCLUDED
