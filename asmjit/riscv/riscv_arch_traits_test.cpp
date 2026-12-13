// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/core/arch_traits.h>
#include <asmjit/riscv/riscv_arch_traits_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(Tests)

TEST_CASE(riscv_arch_traits) {
  const ArchTraits& rv32 = ArchTraits::by_arch(Arch::kRISCV32);
  const ArchTraits& rv64 = ArchTraits::by_arch(Arch::kRISCV64);

  EXPECT_EQ(memcmp(&rv32, &riscv::riscv32_arch_traits, sizeof(ArchTraits)), 0);
  EXPECT_EQ(memcmp(&rv64, &riscv::riscv64_arch_traits, sizeof(ArchTraits)), 0);

  for (const ArchTraits& traits : {rv32, rv64}) {
    EXPECT_EQ(traits.sp_reg_id(), riscv::Gp::kIdSp);
    EXPECT_EQ(traits.fp_reg_id(), riscv::Gp::kIdFp);
    EXPECT_EQ(traits.link_reg_id(), riscv::Gp::kIdLr);
    EXPECT_EQ(traits.pc_reg_id(), 0xFFu);
    EXPECT_EQ(traits.hw_stack_alignment(), 16u);
    EXPECT_EQ(traits.min_stack_offset(), 0xFFFFF800u);
    EXPECT_EQ(traits.max_stack_offset(), 2047u);
    EXPECT_TRUE(traits.has_link_reg());

    for (RegGroup group : {RegGroup::kGp, RegGroup::kVec, RegGroup::kMask, RegGroup::kExtra}) {
      EXPECT_EQ(traits.inst_feature_hints(group), InstHints::kNoHints);
    }

    EXPECT_EQ(traits.type_name_id_by_index(0), ArchTypeNameId::kByte);
    EXPECT_EQ(traits.type_name_id_by_index(1), ArchTypeNameId::kHalf);
    EXPECT_EQ(traits.type_name_id_by_index(2), ArchTypeNameId::kWord);
    EXPECT_EQ(traits.type_name_id_by_index(3), ArchTypeNameId::kDWord);
  }

  EXPECT_TRUE(rv32.has_reg_type(RegType::kGp32));
  EXPECT_FALSE(rv32.has_reg_type(RegType::kGp64));
  EXPECT_FALSE(rv32.has_reg_type(RegType::kVec128));
  EXPECT_FALSE(rv64.has_reg_type(RegType::kGp32));
  EXPECT_TRUE(rv64.has_reg_type(RegType::kGp64));
  EXPECT_FALSE(rv64.has_reg_type(RegType::kVec128));

  const TypeId common_int_types[] = {
    TypeId::kIntPtr, TypeId::kUIntPtr,
    TypeId::kInt8, TypeId::kUInt8,
    TypeId::kInt16, TypeId::kUInt16,
    TypeId::kInt32, TypeId::kUInt32
  };

  for (TypeId type_id : common_int_types) {
    uint32_t index = uint32_t(type_id) - uint32_t(TypeId::_kBaseStart);
    EXPECT_EQ(rv32._type_id_to_reg_type[index], RegType::kGp32);
    EXPECT_EQ(rv64._type_id_to_reg_type[index], RegType::kGp64);
  }

  const TypeId int64_types[] = {TypeId::kInt64, TypeId::kUInt64};
  for (TypeId type_id : int64_types) {
    uint32_t index = uint32_t(type_id) - uint32_t(TypeId::_kBaseStart);
    EXPECT_EQ(rv32._type_id_to_reg_type[index], RegType::kNone);
    EXPECT_EQ(rv64._type_id_to_reg_type[index], RegType::kGp64);
  }

  const TypeId float_types[] = {TypeId::kFloat32, TypeId::kFloat64, TypeId::kFloat80};
  for (TypeId type_id : float_types) {
    uint32_t index = uint32_t(type_id) - uint32_t(TypeId::_kBaseStart);
    EXPECT_EQ(rv32._type_id_to_reg_type[index], RegType::kNone);
    EXPECT_EQ(rv64._type_id_to_reg_type[index], RegType::kNone);
  }
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
