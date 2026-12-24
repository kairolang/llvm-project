; fp128 libm calls use the binary128 names (sqrtf128, ...) on the o32 ABI, where
; long double is double and sqrtl would take a double argument. The n32 and n64
; long double is binary128, so those keep the long double names.
; RUN: llc < %s -mtriple=mips-linux-gnu | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=mipsel-linux-gnu | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=mips-linux-musl | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=mipsel-linux-musl | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=mips64-linux-gnuabi64 | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=mips64el-linux-gnuabi64 | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=mips64-linux-gnuabin32 | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=mips64el-linux-musl -target-abi n32 | FileCheck %s --check-prefixes=LDBL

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
