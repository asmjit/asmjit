// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <asmjit/core/api_build_test_p.h>
#if !defined(ASMJIT_NO_RISCV) && !defined(ASMJIT_NO_COMPILER)

#include <asmjit/core/compiler_test_p.h>
#include <asmjit/riscv/riscv_compiler.h>

ASMJIT_BEGIN_SUB_NAMESPACE(Tests)

TEST_CASE(riscv_compiler_func_no_code) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    cc.add_func(FuncSignature::build<void>());
    cc.end_func();
  });

  tester.execute([&](void* func_ptr, [[maybe_unused]] String& result, [[maybe_unused]] String& expect) {
    using Func = void (*)(void);
    ptr_as_func<Func>(func_ptr)();
    return true;
  });
}

TEST_CASE(riscv_compiler_return_const) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    cc.add_func(FuncSignature::build<int>());

    riscv::Gp result = cc.new_gp32("result");
    cc.addi(result, riscv::zero, 42);
    cc.ret(result);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(void);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)());
    expect.assign_format("ret={%d}", 42);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_add_args) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, int, int>());

    riscv::Gp a = cc.new_gp32("a");
    riscv::Gp b = cc.new_gp32("b");
    riscv::Gp result = cc.new_gp32("result");

    func_node->set_arg(0, a);
    func_node->set_arg(1, b);

    cc.add(result, a, b);
    cc.ret(result);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int, int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(20, 22));
    expect.assign_format("ret={%d}", 42);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_many_args) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, int, int, int, int, int, int, int, int, int>());

    riscv::Gp args[9];
    riscv::Gp result = cc.new_gp32("result");

    for (uint32_t i = 0; i < 9; i++) {
      args[i] = cc.new_gp32("arg%u", i);
      func_node->set_arg(i, args[i]);
    }

    cc.addi(result, riscv::zero, 0);
    for (uint32_t i = 0; i < 9; i++) {
      cc.add(result, result, args[i]);
    }

    cc.ret(result);
    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int, int, int, int, int, int, int, int, int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(1, 2, 3, 4, 5, 6, 7, 8, 9));
    expect.assign_format("ret={%d}", 45);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_loop) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, int>());

    riscv::Gp n = cc.new_gp32("n");
    riscv::Gp seq = cc.new_gp32("seq");
    riscv::Gp acc = cc.new_gp32("acc");

    func_node->set_arg(0, n);

    Label L_Loop = cc.new_label();
    Label L_Done = cc.new_label();

    cc.addi(seq, riscv::zero, 1);
    cc.addi(acc, riscv::zero, 0);

    cc.bind(L_Loop);
    cc.bge(riscv::zero, n, L_Done);
    cc.add(acc, acc, seq);
    cc.addi(seq, seq, 1);
    cc.addi(n, n, -1);
    cc.j(L_Loop);

    cc.bind(L_Done);
    cc.ret(acc);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(10));
    expect.assign_format("ret={%d}", 55);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_indirect_invoke) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, uint64_t, int>());

    riscv::Gp fn = cc.new_gp_ptr("fn");
    riscv::Gp val = cc.new_gp32("val");
    riscv::Gp result = cc.new_gp32("result");

    func_node->set_arg(0, fn);
    func_node->set_arg(1, val);

    InvokeNode* invoke_node;
    cc.invoke(Out(invoke_node), fn, FuncSignature::build<int, int>());
    invoke_node->set_arg(0, val);
    invoke_node->set_ret(0, result);

    cc.addi(result, result, 1);
    cc.ret(result);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(uint64_t, int);

    struct Local {
      static int double_it(int x) noexcept { return x * 2; }
    };

    using TargetFunc = int (*)(int);
    TargetFunc target_fn = &Local::double_it;
    uint64_t target = reinterpret_cast<uint64_t>(target_fn);
    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(target, 21));
    expect.assign_format("ret={%d}", 43);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_direct_invoke_label) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncSignature called_signature = FuncSignature::build<int, int>();
    FuncNode* main_fn = cc.add_func(FuncSignature::build<int, int>());
    FuncNode* called_fn = cc.new_func(called_signature);

    riscv::Gp val = cc.new_gp32("val");
    riscv::Gp result = cc.new_gp32("result");

    main_fn->set_arg(0, val);

    InvokeNode* invoke_node;
    cc.invoke(Out(invoke_node), called_fn->label(), called_signature);
    invoke_node->set_arg(0, val);
    invoke_node->set_ret(0, result);

    cc.addi(result, result, 1);
    cc.ret(result);
    cc.end_func();

    {
      cc.add_func(called_fn);

      riscv::Gp x = cc.new_gp32("x");
      called_fn->set_arg(0, x);

      cc.slli(x, x, 1);
      cc.ret(x);

      cc.end_func();
    }
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(20));
    expect.assign_format("ret={%d}", 41);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_invoke_imm_target) {
  struct Local {
    static int double_it(int x) noexcept { return x * 2; }
  };

  using TargetFunc = int (*)(int);
  TargetFunc target_fn = &Local::double_it;
  uint64_t target = reinterpret_cast<uint64_t>(target_fn);

  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, int>());

    riscv::Gp val = cc.new_gp32("val");
    riscv::Gp result = cc.new_gp32("result");

    func_node->set_arg(0, val);

    InvokeNode* invoke_node;
    cc.invoke(Out(invoke_node), Imm(int64_t(target)), FuncSignature::build<int, int>());
    invoke_node->set_arg(0, val);
    invoke_node->set_ret(0, result);

    cc.addi(result, result, 1);
    cc.ret(result);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(21));
    expect.assign_format("ret={%d}", 43);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_spill_across_call) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  static constexpr uint32_t kValueCount = 20;

  tester.compile([&](riscv::Compiler& cc) {
    FuncSignature called_signature = FuncSignature::build<int, int>();
    FuncNode* main_fn = cc.add_func(FuncSignature::build<int, int>());
    FuncNode* called_fn = cc.new_func(called_signature);

    riscv::Gp seed = cc.new_gp32("seed");
    riscv::Gp values[kValueCount];
    riscv::Gp result = cc.new_gp32("result");
    riscv::Gp dummy = cc.new_gp32("dummy");

    main_fn->set_arg(0, seed);

    for (uint32_t i = 0; i < kValueCount; i++) {
      values[i] = cc.new_gp32("v%u", i);
      cc.addi(values[i], seed, int32_t(i));
    }

    // Clobbers all caller-saved registers - values must be spilled or moved to
    // callee-saved registers.
    InvokeNode* invoke_node;
    cc.invoke(Out(invoke_node), called_fn->label(), called_signature);
    invoke_node->set_arg(0, seed);
    invoke_node->set_ret(0, dummy);

    cc.addi(result, riscv::zero, 0);
    for (uint32_t i = 0; i < kValueCount; i++) {
      cc.add(result, result, values[i]);
    }

    cc.ret(result);
    cc.end_func();

    {
      cc.add_func(called_fn);

      riscv::Gp x = cc.new_gp32("x");
      called_fn->set_arg(0, x);

      cc.addi(x, x, 1);
      cc.ret(x);

      cc.end_func();
    }
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int);

    // sum(seed + i for i in [0, kValueCount)) with seed == 1.
    int32_t expected = int32_t(kValueCount) * 1 + int32_t(kValueCount * (kValueCount - 1) / 2);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(1));
    expect.assign_format("ret={%d}", expected);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_invoke_stack_args) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV64, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncSignature called_signature = FuncSignature::build<int, int, int, int, int, int, int, int, int, int>();
    FuncNode* main_fn = cc.add_func(FuncSignature::build<int, int>());
    FuncNode* called_fn = cc.new_func(called_signature);

    riscv::Gp seed = cc.new_gp32("seed");
    riscv::Gp args[9];
    riscv::Gp result = cc.new_gp32("result");

    main_fn->set_arg(0, seed);

    for (uint32_t i = 0; i < 9; i++) {
      args[i] = cc.new_gp32("arg%u", i);
      cc.addi(args[i], seed, int32_t(i));
    }

    // The last argument is passed on the stack.
    InvokeNode* invoke_node;
    cc.invoke(Out(invoke_node), called_fn->label(), called_signature);
    for (uint32_t i = 0; i < 9; i++) {
      invoke_node->set_arg(i, args[i]);
    }
    invoke_node->set_ret(0, result);

    cc.ret(result);
    cc.end_func();

    {
      cc.add_func(called_fn);

      riscv::Gp values[9];
      riscv::Gp sum = cc.new_gp32("sum");

      for (uint32_t i = 0; i < 9; i++) {
        values[i] = cc.new_gp32("v%u", i);
        called_fn->set_arg(i, values[i]);
      }

      cc.addi(sum, riscv::zero, 0);
      for (uint32_t i = 0; i < 9; i++) {
        cc.add(sum, sum, values[i]);
      }
      cc.ret(sum);

      cc.end_func();
    }
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int);

    // sum(seed + i for i in [0, 9)) with seed == 1 == 45.
    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(1));
    expect.assign_format("ret={%d}", 45);

    return result == expect;
  });
}

TEST_CASE(riscv_compiler_rv32_add_args) {
  CompilerTester<riscv::Compiler> tester(Arch::kRISCV32, test_runner);

  tester.compile([&](riscv::Compiler& cc) {
    FuncNode* func_node = cc.add_func(FuncSignature::build<int, int, int>());

    riscv::Gp zero32 = riscv::Gp::make_r32(riscv::Gp::kIdZero);
    riscv::Gp a = cc.new_gp32("a");
    riscv::Gp b = cc.new_gp32("b");
    riscv::Gp result = cc.new_gp32("result");

    func_node->set_arg(0, a);
    func_node->set_arg(1, b);

    cc.addi(result, zero32, 0);
    cc.add(result, a, b);
    cc.ret(result);

    cc.end_func();
  });

  tester.execute([&](void* func_ptr, String& result, String& expect) {
    using Func = int (*)(int, int);

    result.assign_format("ret={%d}", ptr_as_func<Func>(func_ptr)(20, 22));
    expect.assign_format("ret={%d}", 42);

    return result == expect;
  });
}

ASMJIT_END_SUB_NAMESPACE

#endif // !ASMJIT_NO_RISCV && !ASMJIT_NO_COMPILER
