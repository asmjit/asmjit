// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if defined(ASMJIT_TEST) && !defined(ASMJIT_NO_RISCV)

#include <asmjit/core/misc_p.h>
#include <asmjit/riscv/riscv_operand.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

// riscv::Operand - Tests
// ======================

TEST_CASE(riscv_operand_gp) {
  EXPECT_EQ(w(5), w5);
  EXPECT_EQ(x(5), x5);
  EXPECT_EQ(Gp::make_w(5), gp32(5));
  EXPECT_EQ(Gp::make_x(5), gp64(5));
  EXPECT_EQ(x5.r32(), w5);
  EXPECT_EQ(w5.r64(), x5);
  EXPECT_EQ(x5.w(), w5);
  EXPECT_EQ(w5.x(), x5);

  EXPECT_TRUE(Gp().is_reg());
  EXPECT_TRUE(w0.is_reg());
  EXPECT_TRUE(x0.is_reg());
  EXPECT_EQ(w0.id(), 0u);
  EXPECT_EQ(x0.id(), 0u);
  EXPECT_EQ(zero.id(), Gp::kIdZero);
  EXPECT_EQ(ra.id(), Gp::kIdRa);
  EXPECT_EQ(sp.id(), Gp::kIdSp);
  EXPECT_EQ(fp.id(), Gp::kIdFp);
  EXPECT_EQ(ra.id(), Gp::kIdLr);
  EXPECT_TRUE(zero.is_zero());
  EXPECT_TRUE(w0.is_zero());
  EXPECT_FALSE(ra.is_zero());
  EXPECT_TRUE(sp.is_sp());
  EXPECT_TRUE(w2.is_sp());
  EXPECT_FALSE(zero.is_sp());
  EXPECT_EQ(w0.size(), 4u);
  EXPECT_EQ(x0.size(), 8u);
  EXPECT_EQ(w0.reg_type(), RegType::kGp32);
  EXPECT_EQ(x0.reg_type(), RegType::kGp64);
  EXPECT_EQ(w0.reg_group(), RegGroup::kGp);
  EXPECT_EQ(x0.reg_group(), RegGroup::kGp);

  EXPECT_EQ(zero, x0);
  EXPECT_EQ(ra, x1);
  EXPECT_EQ(sp, x2);
  EXPECT_EQ(gp, x3);
  EXPECT_EQ(tp, x4);
  EXPECT_EQ(t0, x5);
  EXPECT_EQ(t1, x6);
  EXPECT_EQ(t2, x7);
  EXPECT_EQ(s0, x8);
  EXPECT_EQ(fp, s0);
  EXPECT_EQ(s1, x9);
  EXPECT_EQ(a0, x10);
  EXPECT_EQ(a1, x11);
  EXPECT_EQ(a2, x12);
  EXPECT_EQ(a3, x13);
  EXPECT_EQ(a4, x14);
  EXPECT_EQ(a5, x15);
  EXPECT_EQ(a6, x16);
  EXPECT_EQ(a7, x17);
  EXPECT_EQ(s2, x18);
  EXPECT_EQ(s3, x19);
  EXPECT_EQ(s4, x20);
  EXPECT_EQ(s5, x21);
  EXPECT_EQ(s6, x22);
  EXPECT_EQ(s7, x23);
  EXPECT_EQ(s8, x24);
  EXPECT_EQ(s9, x25);
  EXPECT_EQ(s10, x26);
  EXPECT_EQ(s11, x27);
  EXPECT_EQ(t3, x28);
  EXPECT_EQ(t4, x29);
  EXPECT_EQ(t5, x30);
  EXPECT_EQ(t6, x31);
}

TEST_CASE(riscv_operand_mem) {
  riscv::Mem m_base(Globals::NoInit);
  m_base = riscv::Mem();
  EXPECT_EQ(m_base.clone(), riscv::Mem());

  m_base = riscv::ptr(x5);
  EXPECT_TRUE(m_base.has_base());
  EXPECT_EQ(m_base.base_reg(), x5);
  EXPECT_FALSE(m_base.has_index());
  EXPECT_EQ(m_base.offset(), 0);
  EXPECT_FALSE(m_base.has_offset());

  riscv::Mem m_off = riscv::ptr(x25, 128);
  EXPECT_TRUE(m_off.has_base());
  EXPECT_EQ(m_off.base_reg(), x25);
  EXPECT_FALSE(m_off.has_index());
  EXPECT_EQ(m_off.offset(), 128);
  EXPECT_TRUE(m_off.has_offset());
  EXPECT_EQ(m_off.clone(), m_off);
  EXPECT_EQ(Mem(m_off.signature(), 25, 0, 128), m_off);

  EXPECT_NE(m_base, m_off);

  riscv::Mem m_cloned = m_off.clone_adjusted(-128);
  m_cloned.set_base_id(5);
  EXPECT_EQ(m_base, m_cloned);

  riscv::Mem m_min_offset = riscv::ptr(sp, -2048);
  EXPECT_EQ(m_min_offset.offset(), -2048);
  EXPECT_EQ(m_min_offset.clone_adjusted(4095).offset(), 2047);
}

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_TEST && !ASMJIT_NO_RISCV
