// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_p.h>
#if !defined(ASMJIT_NO_RISCV)

#include <asmjit/riscv/riscv_func_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

namespace FuncInternal {

static inline uint32_t native_reg_size(const Environment& environment) noexcept {
  return environment.is_32bit() ? 4u : 8u;
}

static inline RegType native_reg_type(uint32_t reg_size) noexcept {
  return reg_size == 8u ? RegType::kGp64 : RegType::kGp32;
}

ASMJIT_FAVOR_SIZE Error init_call_conv(CallConv& cc, CallConvId call_conv_id, const Environment& environment) noexcept {
  axl::maybe_unused(call_conv_id);

  uint32_t reg_size = native_reg_size(environment);

  cc.set_arch(environment.arch());
  cc.set_strategy(CallConvStrategy::kDefault);
  cc.set_id(CallConvId::kCDecl);

  cc.set_save_restore_reg_size(RegGroup::kGp, reg_size);
  cc.set_save_restore_reg_size(RegGroup::kVec, reg_size);
  cc.set_save_restore_alignment(RegGroup::kGp, 16);
  cc.set_save_restore_alignment(RegGroup::kVec, 16);
  cc.set_save_restore_alignment(RegGroup::kMask, 1);
  cc.set_save_restore_alignment(RegGroup::kExtra, 1);

  // Integer arguments are passed in a0-a7 (x10-x17).
  cc.set_passed_order(RegGroup::kGp, Gp::kIdA0, Gp::kIdA1, Gp::kIdA2, Gp::kIdA3,
                                  Gp::kIdA4, Gp::kIdA5, Gp::kIdA6, Gp::kIdA7);

  cc.set_natural_stack_alignment(16);

  // Callee-saved registers: ra, sp, s0-s11 (x1-x2, x8-x9, x18-x27). The link register
  // (`ra`) is included as it's a regular register that must be saved by functions that
  // call other functions.
  cc.set_preserved_regs(RegGroup::kGp, axl::bit_mask<RegMask>(Gp::kIdRa, Gp::kIdSp,
                                                             Gp::kIdS0, Gp::kIdS1,
                                                             Gp::kIdS2, Gp::kIdS3, Gp::kIdS4, Gp::kIdS5,
                                                             Gp::kIdS6, Gp::kIdS7, Gp::kIdS8, Gp::kIdS9,
                                                             Gp::kIdS10, Gp::kIdS11));
  cc.set_preserved_regs(RegGroup::kVec, 0);
  cc.set_preserved_regs(RegGroup::kMask, 0);
  cc.set_preserved_regs(RegGroup::kExtra, 0);

  return Error::kOk;
}

ASMJIT_FAVOR_SIZE Error init_func_detail(FuncDetail& func, const FuncSignature& signature) noexcept {
  axl::maybe_unused(signature);

  const CallConv& cc = func.call_conv();
  uint32_t arg_count = func.arg_count();

  uint32_t reg_size = Environment::reg_size_of_arch(cc.arch());
  RegType reg_type = native_reg_type(reg_size);

  if (func.has_ret()) {
    for (uint32_t value_index = 0; value_index < Globals::kMaxValuePack; value_index++) {
      TypeId type_id = func._rets[value_index].type_id();

      // Terminate at the first void type (end of the pack).
      if (type_id == TypeId::kVoid) {
        break;
      }

      if (ASMJIT_UNLIKELY(!TypeUtils::is_int(type_id))) {
        return make_error(Error::kInvalidRegType);
      }

      // Only a0 and a1 are used to pass return values.
      if (ASMJIT_UNLIKELY(value_index >= 2u)) {
        return make_error(Error::kInvalidState);
      }

      func._rets[value_index].init_reg(reg_type, Gp::kIdA0 + value_index, type_id);
    }
  }

  uint32_t gpz_pos = 0;
  uint32_t stack_offset = 0;

  for (uint32_t i = 0; i < arg_count; i++) {
    FuncValue& arg = func._args[i][0];
    TypeId type_id = arg.type_id();

    if (ASMJIT_UNLIKELY(!TypeUtils::is_int(type_id))) {
      return make_error(Error::kInvalidRegType);
    }

    if (gpz_pos < 8u) {
      uint32_t reg_id = Gp::kIdA0 + gpz_pos;

      arg.assign_reg_data(reg_type, reg_id);
      func.add_used_regs(RegGroup::kGp, axl::bit_mask<RegMask>(reg_id));
      gpz_pos++;
    }
    else {
      uint32_t size = axl::max<uint32_t>(TypeUtils::size_of(type_id), reg_size);
      stack_offset = axl::align_up(stack_offset, reg_size);
      arg.assign_stack_offset(int32_t(stack_offset));
      stack_offset += size;
    }
  }

  func._arg_stack_size = axl::align_up(stack_offset, reg_size);
  return Error::kOk;
}

} // {FuncInternal}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV
