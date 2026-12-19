// REQUIRES: webassembly-registered-target

// The backend soft-promotes bf16 like f16 and calls __trunc{s,d}fbf2 for a
// narrowing, reading the raw 16 bits from an i32. The compiler-rt definitions
// must return those bits (uint16_t), not a __bf16, which is an f32 in the wasm
// C ABI.

// RUN: %clang --target=wasm32-unknown-unknown -O1 -S -o - %S/../../../../compiler-rt/lib/builtins/truncsfbf2.c | FileCheck %s --check-prefix=SF
// RUN: %clang --target=wasm32-unknown-unknown -O1 -S -o - %S/../../../../compiler-rt/lib/builtins/truncdfbf2.c | FileCheck %s --check-prefix=DF
// RUN: %clang --target=wasm64-unknown-unknown -O1 -S -o - %S/../../../../compiler-rt/lib/builtins/truncsfbf2.c | FileCheck %s --check-prefix=SF
// RUN: %clang --target=wasm64-unknown-unknown -O1 -S -o - %S/../../../../compiler-rt/lib/builtins/truncdfbf2.c | FileCheck %s --check-prefix=DF

// SF: .functype __truncsfbf2 (f32) -> (i32)
// DF: .functype __truncdfbf2 (f64) -> (i32)
