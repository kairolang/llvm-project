; fp128 libm calls use the binary128 names (sqrtf128, ...) wherever long double
; is not binary128; the long double names (sqrtl, ...) would take an x87 or a
; double argument there.
; RUN: llc < %s -mtriple=armv7-linux-musleabihf | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=armv7-linux-gnueabihf | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=thumbv7-w64-windows-gnu | FileCheck %s --check-prefixes=F128
; RUN: llc < %s -mtriple=thumbv7-pc-windows-msvc | FileCheck %s --check-prefixes=F128
; RUN: llc < %s -mtriple=armv7-none-eabihf | FileCheck %s --check-prefixes=F128,NOSINCOS

define fp128 @test_sqrt(fp128 %x) nounwind {
; F128-LABEL: test_sqrt:
; F128: sqrtf128
; LDBL-LABEL: test_sqrt:
; LDBL: sqrtl
  %r = call fp128 @llvm.sqrt.f128(fp128 %x)
  ret fp128 %r
}

define fp128 @test_fma(fp128 %a, fp128 %b, fp128 %c) nounwind {
; F128-LABEL: test_fma:
; F128: fmaf128
; LDBL-LABEL: test_fma:
; LDBL: fmal
  %r = call fp128 @llvm.fma.f128(fp128 %a, fp128 %b, fp128 %c)
  ret fp128 %r
}

define fp128 @test_sin(fp128 %x) nounwind {
; F128-LABEL: test_sin:
; F128: sinf128
; LDBL-LABEL: test_sin:
; LDBL: sinl
  %r = call fp128 @llvm.sin.f128(fp128 %x)
  ret fp128 %r
}

; sincosf128 only where the C library has sincos.
define { fp128, fp128 } @test_sincos(fp128 %x) nounwind {
; SINCOS-LABEL: test_sincos:
; SINCOS: sincosf128
; NOSINCOS-LABEL: test_sincos:
; NOSINCOS-DAG: sinf128
; NOSINCOS-DAG: cosf128
  %r = call { fp128, fp128 } @llvm.sincos.f128(fp128 %x)
  ret { fp128, fp128 } %r
}
