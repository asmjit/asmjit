// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if defined(ASMJIT_TEST) && !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_LOGGING)

#include <asmjit/axl/commons.h>
#include <asmjit/riscv/riscv_formatter_p.h>
#include <asmjit/riscv/riscv_globals.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_NAMESPACE

TEST_CASE(riscv_formatter_operands) {
  using namespace riscv;
  Arch arch = Arch::kRISCV64;

  auto expect_operand = [&](const char* str, const Operand& op) {
    String sb;
    EXPECT_OK(riscv::FormatterInternal::format_operand(sb, FormatFlags::kNone, nullptr, arch, op));
    EXPECT_EQ(sb, Span<const char>(str, strlen(str)));
  };

  auto expect_operand_f = [&](const char* str, FormatFlags flags, const Operand& op) {
    String sb;
    EXPECT_OK(riscv::FormatterInternal::format_operand(sb, flags, nullptr, arch, op));
    EXPECT_EQ(sb, Span<const char>(str, strlen(str)));
  };

  expect_operand("x0", zero);
  expect_operand("x1", w1);
  expect_operand("x23", w(23));
  expect_operand("x24", x(24));
  expect_operand("0(x2)", ptr(sp));
  expect_operand("-16(x2)", ptr(sp, -16));
  expect_operand("128(x3)", ptr(x3, 128));
  expect_operand("0", imm(0));
  expect_operand("-1", imm(-1));
  expect_operand("10", imm(10));
  expect_operand_f("0xA", FormatFlags::kHexImms, imm(10));
  expect_operand_f("9", FormatFlags::kHexImms, imm(9));
}

template<typename... Args>
static void expect_formatted_riscv_inst(const char* str, FormatFlags flags, Arch arch, BaseInst base_inst, Args&&... args) noexcept {
  String sb;
  Operand_ operands[Globals::kMaxOpCount] = {axl::forward<Args>(args)...};

  EXPECT_OK(riscv::FormatterInternal::format_instruction(sb, flags, nullptr, arch, base_inst, {operands, sizeof...(Args)}));
  EXPECT_EQ(sb, Span<const char>(str, strlen(str)));
}

TEST_CASE(riscv_formatter_instructions) {
  using namespace riscv;
  FormatFlags nf = FormatFlags::kNone;
  Arch arch = Arch::kRISCV64;

  expect_formatted_riscv_inst("jalr x0, x1, 0", nf, arch, BaseInst(Inst::kIdJalr), zero, ra, imm(0));
  expect_formatted_riscv_inst("add x1, x2, x3", nf, arch, BaseInst(Inst::kIdAdd), x1, x2, x3);
  expect_formatted_riscv_inst("addi x1, x2, -1", nf, arch, BaseInst(Inst::kIdAddi), x1, x2, imm(-1));
  expect_formatted_riscv_inst("ld x1, 8(x2)", nf, arch, BaseInst(Inst::kIdLd), x1, ptr(x2, 8));
  expect_formatted_riscv_inst("fence.i", nf, arch, BaseInst(Inst::kIdFenceI));
}

ASMJIT_END_NAMESPACE

#endif // ASMJIT_TEST && !ASMJIT_NO_RISCV && !ASMJIT_NO_LOGGING
