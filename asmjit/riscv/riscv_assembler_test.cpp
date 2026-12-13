// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/core/assembler_test_p.h>
#include <asmjit/riscv/riscv_assembler.h>

ASMJIT_BEGIN_SUB_NAMESPACE(Tests)

TEST_CASE(riscv_assembler_emit_rv64) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV64);

  // Reference encodings were generated independently with LLVM MC (RV64IM).
  EXPECT_VALID_INSTRUCTION("B3003100", add(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9300F1FF", addi(x1, x2, -1));
  EXPECT_VALID_INSTRUCTION("9B001100", addiw(x1, x2, 1));
  EXPECT_VALID_INSTRUCTION("BB003100", addw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3703100", and_(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9370F1FF", andi(x1, x2, -1));
  EXPECT_VALID_INSTRUCTION("97503412", auipc(x1, 0x12345));
  EXPECT_VALID_INSTRUCTION("63802000", beq(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("63D02000", bge(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("63F02000", bgeu(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("63C02000", blt(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("63E02000", bltu(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("63902000", bne(x1, x2, imm(0)));
  EXPECT_VALID_INSTRUCTION("B3403102", div(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3503102", divu(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB503102", divuw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB403102", divw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("73001000", ebreak());
  EXPECT_VALID_INSTRUCTION("73000000", ecall());
  EXPECT_VALID_INSTRUCTION("0F00F00F", fence(imm(15), imm(15)));
  EXPECT_VALID_INSTRUCTION("0F100000", fence_i());
  EXPECT_VALID_INSTRUCTION("EF000000", jal(x1, imm(0)));
  EXPECT_VALID_INSTRUCTION("E700C1FF", jalr(x1, x2, -4));
  EXPECT_VALID_INSTRUCTION("83000180", lb(x1, ptr(x2, -2048)));
  EXPECT_VALID_INSTRUCTION("8340F17F", lbu(x1, ptr(x2, 2047)));
  EXPECT_VALID_INSTRUCTION("83308100", ld(x1, ptr(x2, 8)));
  EXPECT_VALID_INSTRUCTION("83102100", lh(x1, ptr(x2, 2)));
  EXPECT_VALID_INSTRUCTION("83504100", lhu(x1, ptr(x2, 4)));
  EXPECT_VALID_INSTRUCTION("B7503412", lui(x1, 0x12345));
  EXPECT_VALID_INSTRUCTION("83204100", lw(x1, ptr(x2, 4)));
  EXPECT_VALID_INSTRUCTION("83604100", lwu(x1, ptr(x2, 4)));
  EXPECT_VALID_INSTRUCTION("B3003102", mul(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3103102", mulh(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3203102", mulhsu(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3303102", mulhu(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB003102", mulw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3603100", or_(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("93601100", ori(x1, x2, 1));
  EXPECT_VALID_INSTRUCTION("B3603102", rem(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3703102", remu(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB703102", remuw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB603102", remw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("23001180", sb(x1, ptr(x2, -2048)));
  EXPECT_VALID_INSTRUCTION("23341100", sd(x1, ptr(x2, 8)));
  EXPECT_VALID_INSTRUCTION("23111100", sh(x1, ptr(x2, 2)));
  EXPECT_VALID_INSTRUCTION("B3103100", sll(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9310F103", slli(x1, x2, 63));
  EXPECT_VALID_INSTRUCTION("9B10F101", slliw(x1, x2, 31));
  EXPECT_VALID_INSTRUCTION("BB103100", sllw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3203100", slt(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9320F1FF", slti(x1, x2, -1));
  EXPECT_VALID_INSTRUCTION("93301100", sltiu(x1, x2, 1));
  EXPECT_VALID_INSTRUCTION("B3303100", sltu(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3503140", sra(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9350F143", srai(x1, x2, 63));
  EXPECT_VALID_INSTRUCTION("9B50F141", sraiw(x1, x2, 31));
  EXPECT_VALID_INSTRUCTION("BB503140", sraw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3503100", srl(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9350F103", srli(x1, x2, 63));
  EXPECT_VALID_INSTRUCTION("9B50F101", srliw(x1, x2, 31));
  EXPECT_VALID_INSTRUCTION("BB503100", srlw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("B3003140", sub(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("BB003140", subw(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("23221100", sw(x1, ptr(x2, 4)));
  EXPECT_VALID_INSTRUCTION("B3403100", xor_(x1, x2, x3));
  EXPECT_VALID_INSTRUCTION("9340F1FF", xori(x1, x2, -1));
}

TEST_CASE(riscv_assembler_emit_rv32) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV32);

  EXPECT_VALID_INSTRUCTION("B3003100", add(w1, w2, w3));
  EXPECT_VALID_INSTRUCTION("9300F1FF", addi(w1, w2, -1));
  EXPECT_VALID_INSTRUCTION("9310F101", slli(w1, w2, 31));
  EXPECT_VALID_INSTRUCTION("83204100", lw(w1, ptr(w2, 4)));
  EXPECT_VALID_INSTRUCTION("23221100", sw(w1, ptr(w2, 4)));

  EXPECT_INVALID_INSTRUCTION(Error::kInvalidInstruction, addiw(w1, w2, 1));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidInstruction, ld(w1, ptr(w2)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidInstruction, sd(w1, ptr(w2)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidRegType, addi(w1, x2, 0));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, slli(w1, w2, 32));
}

TEST_CASE(riscv_assembler_labels) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV64);

  EXPECT_OK(tester.assembler.bind(tester.L0));
  EXPECT_VALID_INSTRUCTION("63802000", beq(x1, x2, tester.L0));

  EXPECT_OK(tester.assembler.beq(x1, x2, tester.L0));
  EXPECT_OK(tester.assembler.bind(tester.L0));
  tester.expect_valid_instruction("beq(x1, x2, forward_label)", "63822000");

  EXPECT_OK(tester.assembler.bind(tester.L0));
  EXPECT_OK(tester.assembler.nop());
  EXPECT_OK(tester.assembler.beq(x1, x2, tester.L0));
  tester.expect_valid_instruction("beq(x1, x2, backward_label)", "13000000E38E20FE");

  EXPECT_OK(tester.assembler.bind(tester.L0));
  EXPECT_VALID_INSTRUCTION("EF000000", jal(x1, tester.L0));

  EXPECT_OK(tester.assembler.jal(x1, tester.L0));
  EXPECT_OK(tester.assembler.bind(tester.L0));
  tester.expect_valid_instruction("jal(x1, forward_label)", "EF004000");

  EXPECT_OK(tester.assembler.bind(tester.L0));
  EXPECT_OK(tester.assembler.nop());
  EXPECT_OK(tester.assembler.jal(x1, tester.L0));
  tester.expect_valid_instruction("jal(x1, backward_label)", "13000000EFF0DFFF");
}

TEST_CASE(riscv_assembler_absolute_targets) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV64, 0x200000);

  EXPECT_VALID_INSTRUCTION("63822000", beq(x1, x2, imm(0x200004)));
  EXPECT_VALID_INSTRUCTION("E38F207E", beq(x1, x2, imm(0x200000 + 4094)));
  EXPECT_VALID_INSTRUCTION("63802080", beq(x1, x2, imm(0x200000 - 4096)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, beq(x1, x2, imm(0x200000 + 4096)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, beq(x1, x2, imm(0x200000 - 4098)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, beq(x1, x2, imm(0x200001)));

  EXPECT_VALID_INSTRUCTION("EF004000", jal(x1, imm(0x200004)));
  EXPECT_VALID_INSTRUCTION("EFF0FF7F", jal(x1, imm(0x200000 + 1048574)));
  EXPECT_VALID_INSTRUCTION("EF000080", jal(x1, imm(0x200000 - 1048576)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, jal(x1, imm(0x200000 + 1048576)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, jal(x1, imm(0x200000 - 1048578)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, jal(x1, imm(0x200001)));
}

TEST_CASE(riscv_assembler_relocation) {
  using namespace riscv;
  CodeHolder code;
  EXPECT_OK(code.init(Environment(Arch::kRISCV64)));

  Assembler a(&code);
  EXPECT_OK(a.beq(x1, x2, imm(0x200004)));
  EXPECT_OK(a.jal(x1, imm(0x200004)));
  EXPECT_OK(code.relocate_to_base(0x200000));

  String encoded;
  encoded.append_hex(code.text_section()->data(), code.text_section()->buffer_size());
  EXPECT_EQ(encoded, Span<const char>("63822000EF000000", 16));
}

TEST_CASE(riscv_assembler_invalid_operands) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV64);

  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, addi(x1, x2, 2048));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, addi(x1, x2, -2049));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, slli(x1, x2, 64));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, slliw(x1, x2, 32));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, lw(x1, ptr(x2, 2048)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidDisplacement, sw(x1, ptr(x2, -2049)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidRegType, add(x1, w2, x3));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidRegType, lw(x1, ptr(w2)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidInstruction, _emitI(Inst::kIdSd, x1, ptr(x2), imm(0)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, fence(imm(16), imm(0)));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidImmediate, fence(imm(0), imm(-1)));
}

TEST_CASE(riscv_assembler_align) {
  using namespace riscv;
  AssemblerTester<Assembler> tester(test_runner, Arch::kRISCV64);

  EXPECT_OK(tester.assembler.nop());
  EXPECT_OK(tester.assembler.align(AlignMode::kCode, 16));
  tester.expect_valid_instruction("align(code, 16)", "13000000130000001300000013000000");

  EXPECT_OK(tester.assembler.embed_uint8(0));
  EXPECT_INVALID_INSTRUCTION(Error::kInvalidState, align(AlignMode::kCode, 4));
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
