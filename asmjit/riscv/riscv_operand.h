// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_OPERAND_H_INCLUDED
#define ASMJIT_RISCV_RISCV_OPERAND_H_INCLUDED

#include <asmjit/core/operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \addtogroup asmjit_riscv
//! \{

//! General purpose register (RISC-V).
class Gp : public UniGp {
public:
  ASMJIT_DEFINE_ABSTRACT_REG(Gp, UniGp)

  //! \name Constants
  //! \{

  //! Special register id.
  enum Id : uint32_t {
    //! Zero register id.
    kIdZero = 0,
    //! Return address register id.
    kIdRa = 1,
    //! Stack pointer register id.
    kIdSp = 2,
    //! Global pointer register id.
    kIdGp = 3,
    //! Thread pointer register id.
    kIdTp = 4,
    //! Temporary register t0 id.
    kIdT0 = 5,
    //! Temporary register t1 id.
    kIdT1 = 6,
    //! Temporary register t2 id.
    kIdT2 = 7,
    //! Saved (frame pointer) register s0 id.
    kIdS0 = 8,
    //! Frame pointer register id.
    kIdFp = 8,
    //! Saved register s1 id.
    kIdS1 = 9,

    //! Argument register a0 id.
    kIdA0 = 10,
    //! Argument register a1 id.
    kIdA1 = 11,
    //! Argument register a2 id.
    kIdA2 = 12,
    //! Argument register a3 id.
    kIdA3 = 13,
    //! Argument register a4 id.
    kIdA4 = 14,
    //! Argument register a5 id.
    kIdA5 = 15,
    //! Argument register a6 id.
    kIdA6 = 16,
    //! Argument register a7 id.
    kIdA7 = 17,

    //! Saved register s2 id.
    kIdS2 = 18,
    //! Saved register s3 id.
    kIdS3 = 19,
    //! Saved register s4 id.
    kIdS4 = 20,
    //! Saved register s5 id.
    kIdS5 = 21,
    //! Saved register s6 id.
    kIdS6 = 22,
    //! Saved register s7 id.
    kIdS7 = 23,
    //! Saved register s8 id.
    kIdS8 = 24,
    //! Saved register s9 id.
    kIdS9 = 25,
    //! Saved register s10 id.
    kIdS10 = 26,
    //! Saved register s11 id.
    kIdS11 = 27,

    //! Temporary register t3 id.
    kIdT3 = 28,
    //! Temporary register t4 id.
    kIdT4 = 29,
    //! Temporary register t5 id.
    kIdT5 = 30,
    //! Temporary register t6 id.
    kIdT6 = 31,

    //! Link register id.
    kIdLr = 1
  };

  //! \}

  //! \name Static Constructors
  //! \{

  //! Creates a new 32-bit general purpose register (W) having the given register id `reg_id`.
  [[nodiscard]]
  static ASMJIT_INLINE_CONSTEXPR Gp make_r32(uint32_t reg_id) noexcept { return Gp(signature_of_t<RegType::kGp32>(), reg_id); }

  //! Creates a new 64-bit general purpose register (X) having the given register id `reg_id`.
  [[nodiscard]]
  static ASMJIT_INLINE_CONSTEXPR Gp make_r64(uint32_t reg_id) noexcept { return Gp(signature_of_t<RegType::kGp64>(), reg_id); }

  //! Creates a new 32-bit general purpose register (W) having the given register id `reg_id`.
  [[nodiscard]]
  static ASMJIT_INLINE_CONSTEXPR Gp make_w(uint32_t reg_id) noexcept { return make_r32(reg_id); }

  //! Creates a new 64-bit general purpose register (X) having the given register id `reg_id`.
  [[nodiscard]]
  static ASMJIT_INLINE_CONSTEXPR Gp make_x(uint32_t reg_id) noexcept { return make_r64(reg_id); }

  //! \}

  //! \name Gp Register Accessors
  //! \{

  //! Tests whether this register is the zero register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR bool is_zero() const noexcept { return id() == kIdZero; }

  //! Tests whether this register is the stack pointer register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR bool is_sp() const noexcept { return id() == kIdSp; }

  //! Clones and casts this register to a 32-bit (W) register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR Gp r32() const noexcept { return make_r32(id()); }

  //! Clones and casts this register to a 64-bit (X) register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR Gp r64() const noexcept { return make_r64(id()); }

  //! Clones and casts this register to a 32-bit (W) register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR Gp w() const noexcept { return r32(); }

  //! Clones and casts this register to a 64-bit (X) register.
  [[nodiscard]]
  ASMJIT_INLINE_CONSTEXPR Gp x() const noexcept { return r64(); }

  //! \}
};

//! Memory operand (RISC-V).
//!
//! RISC-V memory operands only support a base general purpose register and a signed 12-bit byte offset. Offset
//! validation is performed by the assembler.
class Mem : public BaseMem {
public:
  //! \name Construction & Destruction
  //! \{

  //! Constructs a default `Mem` operand, that points to [0].
  ASMJIT_INLINE_CONSTEXPR Mem() noexcept
    : BaseMem() {}

  ASMJIT_INLINE_CONSTEXPR Mem(const Mem& other) noexcept
    : BaseMem(other) {}

  ASMJIT_INLINE_NODEBUG explicit Mem(Globals::NoInit_) noexcept
    : BaseMem(Globals::NoInit) {}

  ASMJIT_INLINE_CONSTEXPR Mem(const Signature& signature, uint32_t base_id, uint32_t index_id, int32_t offset) noexcept
    : BaseMem(signature, base_id, index_id, offset) {}

  ASMJIT_INLINE_CONSTEXPR explicit Mem(const Reg& base, int32_t off = 0, Signature signature = Signature{0}) noexcept
    : BaseMem(Signature::from_op_type(OperandType::kMem) |
              Signature::from_mem_base_type(base.reg_type()) |
              signature, base.id(), 0, off) {}

  //! \}

  //! \name Overloaded Operators
  //! \{

  ASMJIT_INLINE_CONSTEXPR Mem& operator=(const Mem& other) noexcept {
    copy_from(other);
    return *this;
  }

  //! \}

  //! \name Clone
  //! \{

  //! Clones the memory operand.
  ASMJIT_INLINE_CONSTEXPR Mem clone() const noexcept { return Mem(*this); }

  //! Returns a new memory operand adjusted by `off`.
  ASMJIT_INLINE_CONSTEXPR Mem clone_adjusted(int64_t off) const noexcept {
    Mem result(*this);
    result.add_offset(off);
    return result;
  }

  //! \}

  //! \name Base
  //! \{

  //! Converts memory `base_type` and `base_id` to a `Reg` instance.
  //!
  //! The memory must have a valid base register otherwise the result will be wrong.
  ASMJIT_INLINE_NODEBUG Reg base_reg() const noexcept { return Reg::from_type_and_id(base_type(), base_id()); }

  //! \}
};

#ifndef _DOXYGEN
namespace regs {
#endif

//! Creates a 32-bit W register operand.
[[nodiscard]]
static ASMJIT_INLINE_CONSTEXPR Gp w(uint32_t id) noexcept { return Gp::make_r32(id); }

//! Creates a 32-bit W register operand.
[[nodiscard]]
static ASMJIT_INLINE_CONSTEXPR Gp gp32(uint32_t id) noexcept { return Gp::make_r32(id); }

//! Creates a 64-bit X register operand.
[[nodiscard]]
static ASMJIT_INLINE_CONSTEXPR Gp x(uint32_t id) noexcept { return Gp::make_r64(id); }

//! Creates a 64-bit X register operand.
[[nodiscard]]
static ASMJIT_INLINE_CONSTEXPR Gp gp64(uint32_t id) noexcept { return Gp::make_r64(id); }

static constexpr Gp w0 = Gp::make_r32(0);
static constexpr Gp w1 = Gp::make_r32(1);
static constexpr Gp w2 = Gp::make_r32(2);
static constexpr Gp w3 = Gp::make_r32(3);
static constexpr Gp w4 = Gp::make_r32(4);
static constexpr Gp w5 = Gp::make_r32(5);
static constexpr Gp w6 = Gp::make_r32(6);
static constexpr Gp w7 = Gp::make_r32(7);
static constexpr Gp w8 = Gp::make_r32(8);
static constexpr Gp w9 = Gp::make_r32(9);
static constexpr Gp w10 = Gp::make_r32(10);
static constexpr Gp w11 = Gp::make_r32(11);
static constexpr Gp w12 = Gp::make_r32(12);
static constexpr Gp w13 = Gp::make_r32(13);
static constexpr Gp w14 = Gp::make_r32(14);
static constexpr Gp w15 = Gp::make_r32(15);
static constexpr Gp w16 = Gp::make_r32(16);
static constexpr Gp w17 = Gp::make_r32(17);
static constexpr Gp w18 = Gp::make_r32(18);
static constexpr Gp w19 = Gp::make_r32(19);
static constexpr Gp w20 = Gp::make_r32(20);
static constexpr Gp w21 = Gp::make_r32(21);
static constexpr Gp w22 = Gp::make_r32(22);
static constexpr Gp w23 = Gp::make_r32(23);
static constexpr Gp w24 = Gp::make_r32(24);
static constexpr Gp w25 = Gp::make_r32(25);
static constexpr Gp w26 = Gp::make_r32(26);
static constexpr Gp w27 = Gp::make_r32(27);
static constexpr Gp w28 = Gp::make_r32(28);
static constexpr Gp w29 = Gp::make_r32(29);
static constexpr Gp w30 = Gp::make_r32(30);
static constexpr Gp w31 = Gp::make_r32(31);

static constexpr Gp x0 = Gp::make_r64(0);
static constexpr Gp x1 = Gp::make_r64(1);
static constexpr Gp x2 = Gp::make_r64(2);
static constexpr Gp x3 = Gp::make_r64(3);
static constexpr Gp x4 = Gp::make_r64(4);
static constexpr Gp x5 = Gp::make_r64(5);
static constexpr Gp x6 = Gp::make_r64(6);
static constexpr Gp x7 = Gp::make_r64(7);
static constexpr Gp x8 = Gp::make_r64(8);
static constexpr Gp x9 = Gp::make_r64(9);
static constexpr Gp x10 = Gp::make_r64(10);
static constexpr Gp x11 = Gp::make_r64(11);
static constexpr Gp x12 = Gp::make_r64(12);
static constexpr Gp x13 = Gp::make_r64(13);
static constexpr Gp x14 = Gp::make_r64(14);
static constexpr Gp x15 = Gp::make_r64(15);
static constexpr Gp x16 = Gp::make_r64(16);
static constexpr Gp x17 = Gp::make_r64(17);
static constexpr Gp x18 = Gp::make_r64(18);
static constexpr Gp x19 = Gp::make_r64(19);
static constexpr Gp x20 = Gp::make_r64(20);
static constexpr Gp x21 = Gp::make_r64(21);
static constexpr Gp x22 = Gp::make_r64(22);
static constexpr Gp x23 = Gp::make_r64(23);
static constexpr Gp x24 = Gp::make_r64(24);
static constexpr Gp x25 = Gp::make_r64(25);
static constexpr Gp x26 = Gp::make_r64(26);
static constexpr Gp x27 = Gp::make_r64(27);
static constexpr Gp x28 = Gp::make_r64(28);
static constexpr Gp x29 = Gp::make_r64(29);
static constexpr Gp x30 = Gp::make_r64(30);
static constexpr Gp x31 = Gp::make_r64(31);

static constexpr Gp zero = Gp::make_r64(Gp::kIdZero);
static constexpr Gp ra = Gp::make_r64(Gp::kIdRa);
static constexpr Gp sp = Gp::make_r64(Gp::kIdSp);
static constexpr Gp gp = Gp::make_r64(3);
static constexpr Gp tp = Gp::make_r64(4);
static constexpr Gp t0 = Gp::make_r64(5);
static constexpr Gp t1 = Gp::make_r64(6);
static constexpr Gp t2 = Gp::make_r64(7);
static constexpr Gp s0 = Gp::make_r64(8);
static constexpr Gp fp = s0;
static constexpr Gp s1 = Gp::make_r64(9);
static constexpr Gp a0 = Gp::make_r64(10);
static constexpr Gp a1 = Gp::make_r64(11);
static constexpr Gp a2 = Gp::make_r64(12);
static constexpr Gp a3 = Gp::make_r64(13);
static constexpr Gp a4 = Gp::make_r64(14);
static constexpr Gp a5 = Gp::make_r64(15);
static constexpr Gp a6 = Gp::make_r64(16);
static constexpr Gp a7 = Gp::make_r64(17);
static constexpr Gp s2 = Gp::make_r64(18);
static constexpr Gp s3 = Gp::make_r64(19);
static constexpr Gp s4 = Gp::make_r64(20);
static constexpr Gp s5 = Gp::make_r64(21);
static constexpr Gp s6 = Gp::make_r64(22);
static constexpr Gp s7 = Gp::make_r64(23);
static constexpr Gp s8 = Gp::make_r64(24);
static constexpr Gp s9 = Gp::make_r64(25);
static constexpr Gp s10 = Gp::make_r64(26);
static constexpr Gp s11 = Gp::make_r64(27);
static constexpr Gp t3 = Gp::make_r64(28);
static constexpr Gp t4 = Gp::make_r64(29);
static constexpr Gp t5 = Gp::make_r64(30);
static constexpr Gp t6 = Gp::make_r64(31);

#ifndef _DOXYGEN
} // {regs}

// Make `riscv::regs` accessible through `riscv` namespace as well.
using namespace regs;
#endif

//! \name Memory Operand Construction
//! \{

//! Creates `[base, offset]` memory operand (RISC-V).
[[nodiscard]]
static ASMJIT_INLINE_CONSTEXPR Mem ptr(const Reg& base, int32_t offset = 0) noexcept {
  return Mem(base, offset);
}

//! \}

//! \}

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_OPERAND_H_INCLUDED
