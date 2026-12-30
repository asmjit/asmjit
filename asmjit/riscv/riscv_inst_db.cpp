// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/riscv/riscv_inst_db_p.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)
namespace InstDB {

#define I(OPCODE, ENCODING, FLAGS) InstInfo{OPCODE##u, InstDB::kEncoding##ENCODING, FLAGS, 0}
#define RV64 InstDB::kInstFlagRV64Only
#define MR InstDB::kInstFlagMemRead
#define MW InstDB::kInstFlagMemWrite

ASMJIT_VARAPI const InstInfo _inst_info_table[] = {
  I(0x00000000, None  , 0),          // None
  I(0x00000033, R     , 0),          // add
  I(0x00000013, I     , 0),          // addi
  I(0x0000001B, I     , RV64),       // addiw
  I(0x0000003B, R     , RV64),       // addw
  I(0x00007033, R     , 0),          // and
  I(0x00007013, I     , 0),          // andi
  I(0x00000017, U     , 0),          // auipc
  I(0x00000063, B     , 0),          // beq
  I(0x00005063, B     , 0),          // bge
  I(0x00007063, B     , 0),          // bgeu
  I(0x00004063, B     , 0),          // blt
  I(0x00006063, B     , 0),          // bltu
  I(0x00001063, B     , 0),          // bne
  I(0x02004033, R     , 0),          // div
  I(0x02005033, R     , 0),          // divu
  I(0x0200503B, R     , RV64),       // divuw
  I(0x0200403B, R     , RV64),       // divw
  I(0x00100073, Fixed , 0),          // ebreak
  I(0x00000073, Fixed , 0),          // ecall
  I(0x0000000F, Fence , 0),          // fence
  I(0x0000100F, Fixed , 0),          // fence.i
  I(0x0000006F, J     , 0),          // jal
  I(0x00000067, I     , 0),          // jalr
  I(0x00000003, I     , MR),         // lb
  I(0x00004003, I     , MR),         // lbu
  I(0x00003003, I     , RV64 | MR),  // ld
  I(0x00001003, I     , MR),         // lh
  I(0x00005003, I     , MR),         // lhu
  I(0x00000037, U     , 0),          // lui
  I(0x00002003, I     , MR),         // lw
  I(0x00006003, I     , RV64 | MR),  // lwu
  I(0x02000033, R     , 0),          // mul
  I(0x02001033, R     , 0),          // mulh
  I(0x02002033, R     , 0),          // mulhsu
  I(0x02003033, R     , 0),          // mulhu
  I(0x0200003B, R     , RV64),       // mulw
  I(0x00006033, R     , 0),          // or
  I(0x00006013, I     , 0),          // ori
  I(0x02006033, R     , 0),          // rem
  I(0x02007033, R     , 0),          // remu
  I(0x0200703B, R     , RV64),       // remuw
  I(0x0200603B, R     , RV64),       // remw
  I(0x00000023, S     , MW),         // sb
  I(0x00003023, S     , RV64 | MW),  // sd
  I(0x00001023, S     , MW),         // sh
  I(0x00001033, R     , 0),          // sll
  I(0x00001013, Shift , 0),          // slli
  I(0x0000101B, Shift , RV64),       // slliw
  I(0x0000103B, R     , RV64),       // sllw
  I(0x00002033, R     , 0),          // slt
  I(0x00002013, I     , 0),          // slti
  I(0x00003013, I     , 0),          // sltiu
  I(0x00003033, R     , 0),          // sltu
  I(0x40005033, R     , 0),          // sra
  I(0x40005013, Shift , 0),          // srai
  I(0x4000501B, Shift , RV64),       // sraiw
  I(0x4000503B, R     , RV64),       // sraw
  I(0x00005033, R     , 0),          // srl
  I(0x00005013, Shift , 0),          // srli
  I(0x0000501B, Shift , RV64),       // srliw
  I(0x0000503B, R     , RV64),       // srlw
  I(0x40000033, R     , 0),          // sub
  I(0x4000003B, R     , RV64),       // subw
  I(0x00002023, S     , MW),         // sw
  I(0x00004033, R     , 0),          // xor
  I(0x00004013, I     , 0)           // xori
};

#ifndef ASMJIT_NO_TEXT
ASMJIT_VARAPI const char* const _inst_name_table[] = {
  "",
  "add", "addi", "addiw", "addw", "and", "andi", "auipc",
  "beq", "bge", "bgeu", "blt", "bltu", "bne",
  "div", "divu", "divuw", "divw", "ebreak", "ecall", "fence", "fence.i",
  "jal", "jalr", "lb", "lbu", "ld", "lh", "lhu", "lui", "lw", "lwu",
  "mul", "mulh", "mulhsu", "mulhu", "mulw", "or", "ori",
  "rem", "remu", "remuw", "remw", "sb", "sd", "sh",
  "sll", "slli", "slliw", "sllw", "slt", "slti", "sltiu", "sltu",
  "sra", "srai", "sraiw", "sraw", "srl", "srli", "srliw", "srlw",
  "sub", "subw", "sw", "xor", "xori"
};
#endif

#undef MR
#undef MW
#undef RV64
#undef I

} // {InstDB}
ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
