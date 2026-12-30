// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_BUILDER)

#include <asmjit/riscv/riscv_builder.h>

ASMJIT_BEGIN_SUB_NAMESPACE(Tests)

TEST_CASE(riscv_builder_basics) {
  using namespace riscv;
  Environment env(Arch::kRISCV64);

  auto verify_builder = [](CodeHolder& code, Builder& b) {
    EXPECT_EQ(b.arch(), Arch::kRISCV64);
    EXPECT_TRUE(b.is_64bit());
    EXPECT_FALSE(b.is_32bit());

    Section* section;
    EXPECT_OK(code.new_section(Out(section), ".data"));

    b.addi(a0, zero, 42);
    b.ret();
    b.section(section);
    b.embed_uint32(0x12345678u);

    NodeList nodes = b.node_list();
    BaseNode* node_0 = nodes.first();

    EXPECT_NOT_NULL(node_0);
    EXPECT_TRUE(node_0->is_section());
    EXPECT_EQ(node_0->as<SectionNode>()->section_id(), 0u);

    BaseNode* node_1 = node_0->next();
    EXPECT_NOT_NULL(node_1);
    EXPECT_TRUE(node_1->is_inst());
    EXPECT_EQ(node_1->as<InstNode>()->inst_id(), Inst::kIdAddi);
    EXPECT_EQ(node_1->as<InstNode>()->operands().size(), 3u);
    EXPECT_EQ(node_1->as<InstNode>()->operands()[0], a0);
    EXPECT_EQ(node_1->as<InstNode>()->operands()[1], zero);
    EXPECT_EQ(node_1->as<InstNode>()->operands()[2], imm(42));

    BaseNode* node_2 = node_1->next();
    EXPECT_NOT_NULL(node_2);
    EXPECT_TRUE(node_2->is_inst());
    EXPECT_EQ(node_2->as<InstNode>()->inst_id(), Inst::kIdJalr);

    BaseNode* node_3 = node_2->next();
    EXPECT_NOT_NULL(node_3);
    EXPECT_TRUE(node_3->is_section());
    EXPECT_EQ(node_3->as<SectionNode>()->section_id(), section->section_id());

    BaseNode* node_4 = node_3->next();
    EXPECT_NOT_NULL(node_4);
    EXPECT_TRUE(node_4->is_embed_data());
    EXPECT_EQ(node_4->as<EmbedDataNode>()->data_size(), 4u);
    EXPECT_NULL(node_4->next());

    EXPECT_OK(b.finalize());
  };

  CodeHolder code;
  EXPECT_OK(code.init(env));

  {
    Builder b;
    EXPECT_TRUE(b.is_builder());
    EXPECT_FALSE(b.is_initialized());
    EXPECT_FALSE(b.is_compiler());

    EXPECT_OK(code.attach(&b));
    EXPECT_TRUE(b.is_initialized());
    verify_builder(code, b);

    EXPECT_OK(code.reinit());
    EXPECT_TRUE(b.is_initialized());
    verify_builder(code, b);

    EXPECT_OK(code.detach(&b));
    EXPECT_FALSE(b.is_initialized());
  }

  {
    Builder b(&code);
    EXPECT_TRUE(b.is_initialized());
    verify_builder(code, b);
    EXPECT_OK(code.reinit());
  }
}

TEST_CASE(riscv_builder_labels) {
  using namespace riscv;
  CodeHolder code;
  EXPECT_OK(code.init(Environment(Arch::kRISCV64)));

  Builder b(&code);
  Label loop = b.new_label();
  EXPECT_OK(b.bind(loop));
  EXPECT_OK(b.addi(a0, a0, -1));
  EXPECT_OK(b.bne(a0, zero, loop));
  EXPECT_OK(b.ret());
  EXPECT_OK(b.finalize());

  String encoded;
  encoded.append_hex(code.text_section()->data(), code.text_section()->buffer_size());
  EXPECT_EQ(encoded, Span<const char>("1305F5FFE31E05FE67800000", 24));
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV && !ASMJIT_NO_BUILDER
