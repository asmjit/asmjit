// This file is part of AsmJit project <https://asmjit.com>
//
// See <asmjit/core.h> or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef ASMJIT_RISCV_RISCV_INST_DB_P_H_INCLUDED
#define ASMJIT_RISCV_RISCV_INST_DB_P_H_INCLUDED

#include <asmjit/riscv/riscv_inst_db.h>

ASMJIT_BEGIN_SUB_NAMESPACE(riscv)

//! \cond INTERNAL
namespace InstDB {
#ifndef ASMJIT_NO_TEXT
ASMJIT_VARAPI const char* const _inst_name_table[];
#endif
}
//! \endcond

ASMJIT_END_SUB_NAMESPACE

#endif // ASMJIT_RISCV_RISCV_INST_DB_P_H_INCLUDED
