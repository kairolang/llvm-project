; fp128 libm calls use the binary128 names (sqrtf128, ...) wherever long double
; is not binary128; the long double names (sqrtl, ...) would take an x87 or a
; double argument there.
; RUN: llc < %s -mtriple=x86_64-linux-musl | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=i686-linux-musl | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-linux-gnu | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=i686-linux-gnu | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=x86_64-w64-windows-gnu | FileCheck %s --check-prefixes=F128,SINCOS
; RUN: llc < %s -mtriple=x86_64-apple-macosx10.15 | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-unknown-freebsd | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-unknown-netbsd | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-pc-windows-msvc | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=i686-pc-windows-msvc | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-unknown-uefi | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=x86_64-unknown-none-elf | FileCheck %s --check-prefixes=F128,NOSINCOS
; RUN: llc < %s -mtriple=i686-unknown-none-elf | FileCheck %s --check-prefixes=F128,NOSINCOS
; x86-64 Android's long double is binary128.
; RUN: llc < %s -mtriple=x86_64-linux-android | FileCheck %s --check-prefixes=LDBL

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

define fp128 @test_frexp(fp128 %x) nounwind {
; F128-LABEL: test_frexp:
; F128: frexpf128
; LDBL-LABEL: test_frexp:
; LDBL: frexpl
  %r = call { fp128, i32 } @llvm.frexp.f128.i32(fp128 %x)
  %m = extractvalue { fp128, i32 } %r, 0
  ret fp128 %m
}

define fp128 @test_ldexp(fp128 %x, i32 %e) nounwind {
; F128-LABEL: test_ldexp:
; F128: ldexpf128
; LDBL-LABEL: test_ldexp:
; LDBL: ldexpl
  %r = call fp128 @llvm.ldexp.f128.i32(fp128 %x, i32 %e)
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
