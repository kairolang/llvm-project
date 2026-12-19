; RUN: llc < %s -mtriple=wasm32-unknown-unknown | FileCheck %s
; RUN: llc < %s -mtriple=wasm64-unknown-unknown | FileCheck %s

; bf16 is soft-promoted like f16: a narrowing calls compiler-rt's
; __trunc{s,d}fbf2 and gets the raw 16 bits back in an i32, which is what
; the compiler-rt definition returns (uint16_t). Widening is an inline shift.

; CHECK-DAG: .functype __truncsfbf2 (f32) -> (i32)
; CHECK-DAG: .functype __truncdfbf2 (f64) -> (i32)

define bfloat @f32_to_bf16(float %x) {
; CHECK-LABEL: f32_to_bf16:
; CHECK: call __truncsfbf2
  %r = fptrunc float %x to bfloat
  ret bfloat %r
}

define bfloat @f64_to_bf16(double %x) {
; CHECK-LABEL: f64_to_bf16:
; CHECK: call __truncdfbf2
  %r = fptrunc double %x to bfloat
  ret bfloat %r
}

define float @bf16_to_f32(bfloat %x) {
; CHECK-LABEL: bf16_to_f32:
; CHECK: local.get 0
; CHECK-NEXT: return
  %r = fpext bfloat %x to float
  ret float %r
}
