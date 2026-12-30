// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_ARCH_TRAITS_P_H_INCLUDED
#define ASMJIT_RISCV_RISCV_ARCH_TRAITS_P_H_INCLUDED

#include <asmjit/core/arch_traits.h>
#include <asmjit/core/misc_p.h>
#include <asmjit/core/type.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \cond INTERNAL
//! \addtogroup asmjit_riscv
//! \{

//! RISC-V 32-bit architecture traits (internal).
static const constexpr ArchTraits riscv32_arch_traits = {
  // SP/FP/LR/PC.
  Gp::kIdSp, Gp::kIdFp, Gp::kIdLr, 0xFFu,

  // Reserved.
  { 0u, 0u, 0u },

  // HW stack alignment (RISC-V requires stack aligned to 16 bytes).
  16u,

  // Min/max stack offset - signed 12-bit byte offset.
  0xFFFFF800u, 2047u,

  // Supported register types.
  0u | (1u << uint32_t(RegType::kGp32)),

  // Instruction hints [Gp, Vec, Mask, Extra].
  {{ InstHints::kNoHints, InstHints::kNoHints, InstHints::kNoHints, InstHints::kNoHints }},

  // TypeIdToRegType.
  #define V(index) (index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kIntPtr)  ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUIntPtr) ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt8)    ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt8)   ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt16)   ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt16)  ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt32)   ? RegType::kGp32   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt32)  ? RegType::kGp32   : RegType::kNone)
  {{ ASMJIT_LOOKUP_TABLE_32(V, 0) }},
  #undef V

  // Word names of 8-bit, 16-bit, 32-bit, and 64-bit quantities.
  { ArchTypeNameId::kByte, ArchTypeNameId::kHalf, ArchTypeNameId::kWord, ArchTypeNameId::kDWord }
};

//! RISC-V 64-bit architecture traits (internal).
static const constexpr ArchTraits riscv64_arch_traits = {
  // SP/FP/LR/PC.
  Gp::kIdSp, Gp::kIdFp, Gp::kIdLr, 0xFFu,

  // Reserved.
  { 0u, 0u, 0u },

  // HW stack alignment (RISC-V requires stack aligned to 16 bytes).
  16u,

  // Min/max stack offset - signed 12-bit byte offset.
  0xFFFFF800u, 2047u,

  // Supported register types.
  0u | (1u << uint32_t(RegType::kGp64)),

  // Instruction hints [Gp, Vec, Mask, Extra].
  {{ InstHints::kNoHints, InstHints::kNoHints, InstHints::kNoHints, InstHints::kNoHints }},

  // TypeIdToRegType.
  #define V(index) (index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kIntPtr)  ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUIntPtr) ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt8)    ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt8)   ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt16)   ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt16)  ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt32)   ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt32)  ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kInt64)   ? RegType::kGp64   : \
                    index + uint32_t(TypeId::_kBaseStart) == uint32_t(TypeId::kUInt64)  ? RegType::kGp64   : RegType::kNone)
  {{ ASMJIT_LOOKUP_TABLE_32(V, 0) }},
  #undef V

  // Word names of 8-bit, 16-bit, 32-bit, and 64-bit quantities.
  { ArchTypeNameId::kByte, ArchTypeNameId::kHalf, ArchTypeNameId::kWord, ArchTypeNameId::kDWord }
};

//! \}
//! \endcond

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_ARCH_TRAITS_P_H_INCLUDED
