// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_EMITTER_H_INCLUDED
#define ASMJIT_RISCV_RISCV_EMITTER_H_INCLUDED

#include <asmjit/core/emitter.h>
#include <asmjit/riscv/riscv_inst_db.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

#define ASMJIT_INST_0x(NAME, ID) \
  inline Error NAME() { return _emitter()->_emitI(Inst::kId##ID); }

#define ASMJIT_INST_1x(NAME, ID, T0) \
  inline Error NAME(const T0& o0) { return _emitter()->_emitI(Inst::kId##ID, o0); }

#define ASMJIT_INST_2x(NAME, ID, T0, T1) \
  inline Error NAME(const T0& o0, const T1& o1) { return _emitter()->_emitI(Inst::kId##ID, o0, o1); }

#define ASMJIT_INST_3x(NAME, ID, T0, T1, T2) \
  inline Error NAME(const T0& o0, const T1& o1, const T2& o2) { return _emitter()->_emitI(Inst::kId##ID, o0, o1, o2); }

//! \addtogroup asmjit_riscv
//! \{

//! RISC-V emitter with explicit operands.
template<typename This>
struct EmitterExplicitT {
  //! \cond
  ASMJIT_ATTRIBUTE_NO_SANITIZE_UNDEF ASMJIT_INLINE_NODEBUG This* _emitter() noexcept { return static_cast<This*>(this); }
  ASMJIT_ATTRIBUTE_NO_SANITIZE_UNDEF ASMJIT_INLINE_NODEBUG const This* _emitter() const noexcept { return static_cast<const This*>(this); }
  //! \endcond

  //! Returns a native GP register (32-bit on RV32 and 64-bit on RV64).
  inline Gp gpz(uint32_t id) const noexcept { return Gp(_emitter()->_gp_signature, id); }
  //! Clones `reg` as a native GP register.
  inline Gp gpz(const Gp& reg) const noexcept { return Gp(_emitter()->_gp_signature, reg.id()); }

  //! \name Base Integer Instructions
  //! \{

  ASMJIT_INST_2x(lui, Lui, Gp, Imm)
  ASMJIT_INST_2x(auipc, Auipc, Gp, Imm)

  ASMJIT_INST_2x(jal, Jal, Gp, Label)
  ASMJIT_INST_2x(jal, Jal, Gp, Imm)
  ASMJIT_INST_3x(jalr, Jalr, Gp, Gp, Imm)

  ASMJIT_INST_3x(beq, Beq, Gp, Gp, Label)
  ASMJIT_INST_3x(beq, Beq, Gp, Gp, Imm)
  ASMJIT_INST_3x(bne, Bne, Gp, Gp, Label)
  ASMJIT_INST_3x(bne, Bne, Gp, Gp, Imm)
  ASMJIT_INST_3x(blt, Blt, Gp, Gp, Label)
  ASMJIT_INST_3x(blt, Blt, Gp, Gp, Imm)
  ASMJIT_INST_3x(bge, Bge, Gp, Gp, Label)
  ASMJIT_INST_3x(bge, Bge, Gp, Gp, Imm)
  ASMJIT_INST_3x(bltu, Bltu, Gp, Gp, Label)
  ASMJIT_INST_3x(bltu, Bltu, Gp, Gp, Imm)
  ASMJIT_INST_3x(bgeu, Bgeu, Gp, Gp, Label)
  ASMJIT_INST_3x(bgeu, Bgeu, Gp, Gp, Imm)

  ASMJIT_INST_2x(lb, Lb, Gp, Mem)
  ASMJIT_INST_2x(lh, Lh, Gp, Mem)
  ASMJIT_INST_2x(lw, Lw, Gp, Mem)
  ASMJIT_INST_2x(lbu, Lbu, Gp, Mem)
  ASMJIT_INST_2x(lhu, Lhu, Gp, Mem)
  ASMJIT_INST_2x(lwu, Lwu, Gp, Mem)
  ASMJIT_INST_2x(ld, Ld, Gp, Mem)

  ASMJIT_INST_2x(sb, Sb, Gp, Mem)
  ASMJIT_INST_2x(sh, Sh, Gp, Mem)
  ASMJIT_INST_2x(sw, Sw, Gp, Mem)
  ASMJIT_INST_2x(sd, Sd, Gp, Mem)

  ASMJIT_INST_3x(addi, Addi, Gp, Gp, Imm)
  ASMJIT_INST_3x(addiw, Addiw, Gp, Gp, Imm)
  ASMJIT_INST_3x(slti, Slti, Gp, Gp, Imm)
  ASMJIT_INST_3x(sltiu, Sltiu, Gp, Gp, Imm)
  ASMJIT_INST_3x(xori, Xori, Gp, Gp, Imm)
  ASMJIT_INST_3x(ori, Ori, Gp, Gp, Imm)
  ASMJIT_INST_3x(andi, Andi, Gp, Gp, Imm)
  ASMJIT_INST_3x(slli, Slli, Gp, Gp, Imm)
  ASMJIT_INST_3x(slliw, Slliw, Gp, Gp, Imm)
  ASMJIT_INST_3x(srli, Srli, Gp, Gp, Imm)
  ASMJIT_INST_3x(srliw, Srliw, Gp, Gp, Imm)
  ASMJIT_INST_3x(srai, Srai, Gp, Gp, Imm)
  ASMJIT_INST_3x(sraiw, Sraiw, Gp, Gp, Imm)

  ASMJIT_INST_3x(add, Add, Gp, Gp, Gp)
  ASMJIT_INST_3x(addw, Addw, Gp, Gp, Gp)
  ASMJIT_INST_3x(sub, Sub, Gp, Gp, Gp)
  ASMJIT_INST_3x(subw, Subw, Gp, Gp, Gp)
  ASMJIT_INST_3x(sll, Sll, Gp, Gp, Gp)
  ASMJIT_INST_3x(sllw, Sllw, Gp, Gp, Gp)
  ASMJIT_INST_3x(slt, Slt, Gp, Gp, Gp)
  ASMJIT_INST_3x(sltu, Sltu, Gp, Gp, Gp)
  ASMJIT_INST_3x(xor_, Xor, Gp, Gp, Gp)
  ASMJIT_INST_3x(srl, Srl, Gp, Gp, Gp)
  ASMJIT_INST_3x(srlw, Srlw, Gp, Gp, Gp)
  ASMJIT_INST_3x(sra, Sra, Gp, Gp, Gp)
  ASMJIT_INST_3x(sraw, Sraw, Gp, Gp, Gp)
  ASMJIT_INST_3x(or_, Or, Gp, Gp, Gp)
  ASMJIT_INST_3x(and_, And, Gp, Gp, Gp)

  ASMJIT_INST_2x(fence, Fence, Imm, Imm)
  ASMJIT_INST_0x(fence_i, FenceI)
  ASMJIT_INST_0x(ecall, Ecall)
  ASMJIT_INST_0x(ebreak, Ebreak)

  //! \}

  //! \name Integer Multiply/Divide Instructions
  //! \{

  ASMJIT_INST_3x(mul, Mul, Gp, Gp, Gp)
  ASMJIT_INST_3x(mulh, Mulh, Gp, Gp, Gp)
  ASMJIT_INST_3x(mulhsu, Mulhsu, Gp, Gp, Gp)
  ASMJIT_INST_3x(mulhu, Mulhu, Gp, Gp, Gp)
  ASMJIT_INST_3x(mulw, Mulw, Gp, Gp, Gp)
  ASMJIT_INST_3x(div, Div, Gp, Gp, Gp)
  ASMJIT_INST_3x(divu, Divu, Gp, Gp, Gp)
  ASMJIT_INST_3x(divw, Divw, Gp, Gp, Gp)
  ASMJIT_INST_3x(divuw, Divuw, Gp, Gp, Gp)
  ASMJIT_INST_3x(rem, Rem, Gp, Gp, Gp)
  ASMJIT_INST_3x(remu, Remu, Gp, Gp, Gp)
  ASMJIT_INST_3x(remw, Remw, Gp, Gp, Gp)
  ASMJIT_INST_3x(remuw, Remuw, Gp, Gp, Gp)

  //! \}

  //! \name Common Pseudo-instructions
  //! \{

  inline Error nop() { return addi(zero, zero, 0); }
  inline Error mv(const Gp& rd, const Gp& rs) { return addi(rd, rs, 0); }
  inline Error not_(const Gp& rd, const Gp& rs) { return xori(rd, rs, -1); }
  inline Error neg(const Gp& rd, const Gp& rs) { return sub(rd, zero, rs); }
  inline Error negw(const Gp& rd, const Gp& rs) { return subw(rd, zero, rs); }
  inline Error sext_w(const Gp& rd, const Gp& rs) { return addiw(rd, rs, 0); }
  inline Error seqz(const Gp& rd, const Gp& rs) { return sltiu(rd, rs, 1); }
  inline Error snez(const Gp& rd, const Gp& rs) { return sltu(rd, zero, rs); }
  inline Error sltz(const Gp& rd, const Gp& rs) { return slt(rd, rs, zero); }
  inline Error sgtz(const Gp& rd, const Gp& rs) { return slt(rd, zero, rs); }

  inline Error jal(const Label& target) { return jal(ra, target); }
  inline Error jal(const Imm& target) { return jal(ra, target); }
  inline Error j(const Label& target) { return jal(zero, target); }
  inline Error j(const Imm& target) { return jal(zero, target); }
  inline Error jmp(const Label& target) { return j(target); }
  inline Error jmp(const Imm& target) { return j(target); }
  inline Error call(const Label& target) { return jal(ra, target); }
  inline Error call(const Imm& target) { return jal(ra, target); }
  inline Error jr(const Gp& rs) { return jalr(zero, rs, 0); }
  inline Error ret() { return jalr(zero, ra, 0); }
  inline Error ret(const Gp& link) { return jalr(zero, link, 0); }

  //! \}
};

//! \}

#undef ASMJIT_INST_0x
#undef ASMJIT_INST_1x
#undef ASMJIT_INST_2x
#undef ASMJIT_INST_3x

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_EMITTER_H_INCLUDED
