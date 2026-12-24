; bf16 <-> fp128 has no instruction. The extension goes through f32, which holds
; every bf16. The rounding is one libcall, two steps would round twice.
; RUN: llc < %s -mtriple=aarch64-linux-gnu | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -mattr=+bf16 | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-linux-gnu -O0 | FileCheck %s
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0 -aarch64-neon-syntax=generic | FileCheck %s
; RUN: llc < %s -mtriple=aarch64-w64-windows-gnu | FileCheck %s

define fp128 @extend(bfloat %x) nounwind {
; CHECK-LABEL: extend:
; CHECK: shll v0.4s, v0.4h, #16
; CHECK: __extendsftf2
  %r = fpext bfloat %x to fp128
  ret fp128 %r
}

define bfloat @round(fp128 %x) nounwind {
; CHECK-LABEL: round:
; CHECK-NOT: __trunctfsf2
; CHECK: __trunctfbf2
; CHECK-NOT: __trunctfsf2
; CHECK: ret
  %r = fptrunc fp128 %x to bfloat
  ret bfloat %r
}

define fp128 @extend_strict(bfloat %x) nounwind strictfp {
; CHECK-LABEL: extend_strict:
; CHECK: __extendsftf2
  %r = call fp128 @llvm.experimental.constrained.fpext.f128.bf16(bfloat %x, metadata !"fpexcept.strict") strictfp
  ret fp128 %r
}

define double @extend_strict_f64(bfloat %x) nounwind strictfp {
; CHECK-LABEL: extend_strict_f64:
; CHECK: fcvt d0, s0
  %r = call double @llvm.experimental.constrained.fpext.f64.bf16(bfloat %x, metadata !"fpexcept.strict") strictfp
  ret double %r
}

define bfloat @round_strict(fp128 %x) nounwind strictfp {
; CHECK-LABEL: round_strict:
; CHECK: __trunctfbf2
  %r = call bfloat @llvm.experimental.constrained.fptrunc.bf16.f128(fp128 %x, metadata !"round.tonearest", metadata !"fpexcept.strict") strictfp
  ret bfloat %r
}
