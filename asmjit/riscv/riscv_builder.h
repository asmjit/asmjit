// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_BUILDER_H_INCLUDED
#define ASMJIT_RISCV_RISCV_BUILDER_H_INCLUDED

#include <asmjit/core/build_defs.h>
#ifndef ASMJIT_NO_BUILDER

#include <asmjit/core/builder.h>
#include <asmjit/riscv/riscv_emitter.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \addtogroup asmjit_riscv
//! \{

//! RISC-V builder implementation.
class ASMJIT_VIRTAPI Builder final
  : public BaseBuilder,
    public EmitterExplicitT<Builder> {
public:
  ASMJIT_NONCOPYABLE(Builder)
  using Base = BaseBuilder;

  ASMJIT_API explicit Builder(CodeHolder* code = nullptr) noexcept;
  ASMJIT_API ~Builder() noexcept override;

  ASMJIT_API Error on_attach(CodeHolder& code) noexcept override;
  ASMJIT_API Error on_detach(CodeHolder& code) noexcept override;
  ASMJIT_API Error finalize() override;
};

//! \}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_BUILDER
#endif // ASMJIT_RISCV_RISCV_BUILDER_H_INCLUDED
