; fp128 libm calls use the binary128 names (sqrtf128, ...) wherever long double
; is not binary128; the long double names (sqrtl, ...) would take an x87 or a
; double argument there.
; RUN: llc < %s -mtriple=arm64-apple-macosx11.0 | FileCheck %s --check-prefixes=F128
; RUN: llc < %s -mtriple=aarch64-pc-windows-msvc | FileCheck %s --check-prefixes=F128
; RUN: llc < %s -mtriple=aarch64-w64-windows-gnu | FileCheck %s --check-prefixes=F128
; RUN: llc < %s -mtriple=aarch64-unknown-uefi | FileCheck %s --check-prefixes=F128
; AAPCS64 long double is binary128 on the other OSes.
; RUN: llc < %s -mtriple=aarch64-linux-musl | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=aarch64-linux-gnu | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=aarch64-unknown-freebsd | FileCheck %s --check-prefixes=LDBL
; RUN: llc < %s -mtriple=aarch64-none-elf | FileCheck %s --check-prefixes=LDBL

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
