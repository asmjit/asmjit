// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_BUILDER)

#include <asmjit/riscv/riscv_assembler.h>
#include <asmjit/riscv/riscv_builder.h>
#include <asmjit/riscv/riscv_emit_helper_p.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

Builder::Builder(CodeHolder* code) noexcept : BaseBuilder() {
  _arch_mask = (uint64_t(1) << uint32_t(Arch::kRISCV32)) |
               (uint64_t(1) << uint32_t(Arch::kRISCV64));
  init_emitter_funcs(this);

  if (code) {
    code->attach(this);
  }
}

Builder::~Builder() noexcept {}

Error Builder::on_attach(CodeHolder& code) noexcept {
  ASMJIT_PROPAGATE(Base::on_attach(code));
  _instruction_alignment = uint8_t(4);
  update_emitter_funcs(this);
  return Error::kOk;
}

Error Builder::on_detach(CodeHolder& code) noexcept {
  return Base::on_detach(code);
}

Error Builder::finalize() {
  ASMJIT_PROPAGATE(run_passes());
  Assembler a(_code);
  a.add_encoding_options(encoding_options());
  a.add_diagnostic_options(diagnostic_options());
  return serialize_to(&a);
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV && !ASMJIT_NO_BUILDER
