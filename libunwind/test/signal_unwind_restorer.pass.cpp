// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Ensure that the unwinder crosses a signal frame whose restorer has no unwind
// info, as in musl. The restorer is the test's own and nothing below the signal
// frame is in libc, so the result does not depend on how libc was built.
// REQUIRES: target={{(i.86|x86_64)-.+-linux-(gnu|musl)}}

// TODO: Figure out why this fails with Memory Sanitizer.
// XFAIL: msan

#undef NDEBUG
#include "support/func_bounds.h"
#include <assert.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>
#include <unwind.h>

FUNC_BOUNDS_DECL(main_func);

extern "C" void restorer();
asm(".pushsection .text\n"
    "nop\n" // the lookup of a return address is one byte before it
    "restorer:\n"
#if defined(__x86_64__)
    "mov $0xf, %rax\n"
    "syscall\n"
#else
    "mov $0xad, %eax\n"
    "int $0x80\n"
#endif
    ".popsection\n");

struct kernel_sigaction {
  void (*handler)(int, siginfo_t *, void *);
  unsigned long flags;
  void (*restorer)();
  uint64_t mask;
};

#if defined(__x86_64__)
#define SAVED_PC REG_RIP
#else
#define SAVED_PC REG_EIP
#endif

static sigjmp_buf env;
static uintptr_t fault_pc;
static bool saw_fault_pc;
static bool saw_main;

static _Unwind_Reason_Code frame_handler(struct _Unwind_Context *ctx, void *) {
  int ip_before = 0;
  uintptr_t ip = _Unwind_GetIPInfo(ctx, &ip_before);
  // The interrupted frame reports the faulting instruction itself.
  if (ip == fault_pc && ip_before)
    saw_fault_pc = true;
  if (ip >= (uintptr_t)FUNC_START(main_func) &&
      ip < (uintptr_t)FUNC_END(main_func))
    saw_main = true;
  return _URC_NO_REASON;
}

static void signal_handler(int, siginfo_t *, void *context) {
  fault_pc = static_cast<ucontext_t *>(context)->uc_mcontext.gregs[SAVED_PC];
  // The parameters are the handler's to overwrite, and i386 passes them in the
  // signal frame: the walk must not depend on them.
  *static_cast<void *volatile *>(&context) = nullptr;
  saw_fault_pc = saw_main = false;
  _Unwind_Backtrace(frame_handler, nullptr);
  siglongjmp(env, 1);
}

static int *volatile null_ptr;
static void (*volatile null_func)();

__attribute__((noinline)) static void fault() { *null_ptr = 0; }
__attribute__((noinline)) static void call_null() { null_func(); }

FUNC_ATTR(main_func) int main(int, char **) {
  kernel_sigaction act = {signal_handler,
                          0x04000000 /*SA_RESTORER*/ | SA_SIGINFO, restorer, 0};
  assert(syscall(SYS_rt_sigaction, SIGSEGV, &act, nullptr, 8) == 0);
  if (!sigsetjmp(env, 1))
    fault();
  assert(saw_fault_pc && saw_main);
  // No frame exists at address 0, the walk goes on at the caller.
  if (!sigsetjmp(env, 1))
    call_null();
  assert(saw_main);
  return 0;
}
