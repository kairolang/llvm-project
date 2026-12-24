// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Ensure that the CFI rows up to and including the faulting instruction are
// applied when unwinding the frame a signal interrupted.
// REQUIRES: target={{x86_64-.+-linux-(gnu|musl)}}

// TODO: Figure out why this fails with Memory Sanitizer.
// XFAIL: msan

#undef NDEBUG
#include "support/func_bounds.h"
#include <assert.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <unwind.h>

FUNC_BOUNDS_DECL(main_func);

static _Unwind_Reason_Code frame_handler(struct _Unwind_Context *ctx, void *) {
  uintptr_t ip = _Unwind_GetIP(ctx);
  if (ip >= (uintptr_t)FUNC_START(main_func) &&
      ip < (uintptr_t)FUNC_END(main_func))
    _Exit(0);
  return _URC_NO_REASON;
}

static void signal_handler(int) {
  _Unwind_Backtrace(frame_handler, nullptr);
  _Exit(1);
}

// The load faults right after the second push.
__attribute__((naked)) static void fault_after_push(int *) {
  asm("pushq $0\n"
      ".cfi_adjust_cfa_offset 8\n"
      "pushq $0\n"
      ".cfi_adjust_cfa_offset 8\n"
      "movl (%rdi), %eax\n"
      "addq $16, %rsp\n"
      ".cfi_adjust_cfa_offset -16\n"
      "retq\n");
}

FUNC_ATTR(main_func) int main(int, char **) {
  assert(signal(SIGSEGV, signal_handler) != SIG_ERR);
  fault_after_push(nullptr);
  return 2;
}
