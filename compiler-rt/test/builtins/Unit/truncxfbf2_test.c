// RUN: %clang_builtins %s %librt -o %t && %run %t
// REQUIRES: librt_has_truncxfbf2

#include <stdio.h>
#include <string.h>

#include "fp_test.h"

#if HAS_80_BIT_LONG_DOUBLE && (defined(__x86_64__) || defined(__i386__))

__bf16 __truncxfbf2(xf_float f);

int test_truncxfbf2(uint16_t inputHi, uint64_t inputLo, uint16_t e) {
  xf_float a = F80FromRep80(inputHi, inputLo);
  __bf16 x = __truncxfbf2(a);
  uint16_t rep;
  memcpy(&rep, &x, sizeof(rep));
  if (rep != e) {
    printf("error in test__truncxfbf2(%Lf) = %#.4x, "
           "expected %#.4x\n",
           a, rep, e);
    return 1;
  }
  return 0;
}

int main() {
  // Small positive value
  if (test_truncxfbf2(UINT16_C(0x3ffb), UINT64_C(0xccc0000000000000),
                      UINT16_C(0x3dcd)))
    return 1;

  // Small negative value
  if (test_truncxfbf2(UINT16_C(0xbffb), UINT64_C(0xccc0000000000000),
                      UINT16_C(0xbdcd)))
    return 1;

  // One
  if (test_truncxfbf2(UINT16_C(0x3fff), UINT64_C(0x8000000000000000),
                      UINT16_C(0x3f80)))
    return 1;

  // Zero
  if (test_truncxfbf2(UINT16_C(0x0), UINT64_C(0x0),
                      UINT16_C(0x0000)))
    return 1;

  // Negative zero
  if (test_truncxfbf2(UINT16_C(0x8000), UINT64_C(0x0),
                      UINT16_C(0x8000)))
    return 1;

  // Smallest positive subnormal
  if (test_truncxfbf2(UINT16_C(0x3f7a), UINT64_C(0x8000000000000000),
                      UINT16_C(0x0001)))
    return 1;

  // Smallest positive normal
  if (test_truncxfbf2(UINT16_C(0x3f81), UINT64_C(0x8000000000000000),
                      UINT16_C(0x0080)))
    return 1;

  // Largest finite value
  if (test_truncxfbf2(UINT16_C(0x407e), UINT64_C(0xff00000000000000),
                      UINT16_C(0x7f7f)))
    return 1;

  // Halfway above the largest finite value rounds to infinity
  if (test_truncxfbf2(UINT16_C(0x407e), UINT64_C(0xff80000000000000),
                      UINT16_C(0x7f80)))
    return 1;

  // Halfway, rounds down to even
  if (test_truncxfbf2(UINT16_C(0x3fff), UINT64_C(0x8080000000000000),
                      UINT16_C(0x3f80)))
    return 1;

  // Halfway, rounds up to even
  if (test_truncxfbf2(UINT16_C(0x3fff), UINT64_C(0x8180000000000000),
                      UINT16_C(0x3f82)))
    return 1;

  // Positive infinity
  if (test_truncxfbf2(UINT16_C(0x7fff), UINT64_C(0x8000000000000000),
                      UINT16_C(0x7f80)))
    return 1;

  // Negative infinity
  if (test_truncxfbf2(UINT16_C(0xffff), UINT64_C(0x8000000000000000),
                      UINT16_C(0xff80)))
    return 1;

  // NaN
  if (test_truncxfbf2(UINT16_C(0x7fff), UINT64_C(0xc000000000000000),
                      UINT16_C(0x7fc0)))
    return 1;

  return 0;
}

#else

int main() {
  printf("skipped\n");
  return 0;
}

#endif
