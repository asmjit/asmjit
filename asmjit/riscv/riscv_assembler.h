// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_ASSEMBLER_H_INCLUDED
#define ASMJIT_RISCV_RISCV_ASSEMBLER_H_INCLUDED

#include <asmjit/core/assembler.h>
#include <asmjit/riscv/riscv_emitter.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \addtogroup asmjit_riscv
//! \{

//! RISC-V assembler implementation (RV32/RV64 base integer and M extensions).
class ASMJIT_VIRTAPI Assembler final
  : public BaseAssembler,
    public EmitterExplicitT<Assembler> {
public:
  using Base = BaseAssembler;

  ASMJIT_API Assembler(CodeHolder* code = nullptr) noexcept;
  ASMJIT_API ~Assembler() noexcept override;

  ASMJIT_API Error _emit(InstId inst_id, const Operand_& o0, const Operand_& o1, const Operand_& o2, const Operand_* op_ext) override;
  ASMJIT_API Error align(AlignMode align_mode, uint32_t alignment) override;

  ASMJIT_API Error on_attach(CodeHolder& code) noexcept override;
  ASMJIT_API Error on_detach(CodeHolder& code) noexcept override;
};

//! \}

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_ASSEMBLER_H_INCLUDED
