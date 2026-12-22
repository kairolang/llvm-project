// Without VSX a binary128 value is passed in general-purpose registers and their
// slots, so va_arg must not expect it where a vector register would put it.

// RUN: %clang_cc1 -triple powerpc64-unknown-linux-gnu -mlong-double-128 \
// RUN:   -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=PPC64
// RUN: %clang_cc1 -triple powerpc64-unknown-linux-musl -target-abi elfv2 \
// RUN:   -mlong-double-128 -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=PPC64
// RUN: %clang_cc1 -triple powerpc64le-unknown-linux-gnu -target-cpu pwr9 \
// RUN:   -target-feature -vsx -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=PPC64
// RUN: %clang_cc1 -triple powerpc64le-unknown-linux-gnu -target-cpu pwr8 \
// RUN:   -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=VSX64
// RUN: %clang_cc1 -triple powerpc-unknown-linux-gnu -mlong-double-128 \
// RUN:   -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=PPC32
// RUN: %clang_cc1 -triple powerpc-unknown-linux-musl -target-cpu pwr7 \
// RUN:   -msoft-float -mfloat-abi soft -mlong-double-128 -mabi=ieeelongdouble \
// RUN:   -emit-llvm -o - %s | FileCheck %s --check-prefixes=PPC32
// RUN: %clang_cc1 -triple powerpc-unknown-linux-gnu -target-cpu pwr7 \
// RUN:   -mlong-double-128 -mabi=ieeelongdouble -emit-llvm -o - %s \
// RUN:   | FileCheck %s --check-prefixes=VSX32
// IBM double-double is not binary128 and is read as before.
// RUN: %clang_cc1 -triple powerpc64-unknown-linux-gnu -mlong-double-128 \
// RUN:   -emit-llvm -o - %s | FileCheck %s --check-prefixes=IBM64

#include <stdarg.h>

struct one { long double x; };
struct two { long double x, y; };

void use(long double);
void use_one(struct one);
void use_two(struct two);
void use_complex(_Complex long double);

// PPC64-LABEL: define{{.*}} void @scalar(
// PPC64-NOT: llvm.ptrmask
// PPC64: %[[CUR:.+]] = load ptr, ptr %ap
// PPC64: %[[NEXT:.+]] = getelementptr inbounds i8, ptr %[[CUR]], i64 16
// PPC64: store ptr %[[NEXT]], ptr %ap
// PPC64: load fp128, ptr %[[CUR]], align 8

// VSX64-LABEL: define{{.*}} void @scalar(
// VSX64: call ptr @llvm.ptrmask.p0.i64(ptr %{{.+}}, i64 -16)
// VSX64: load fp128, ptr %{{.+}}, align 16

// IBM64-LABEL: define{{.*}} void @scalar(
// IBM64-NOT: llvm.ptrmask
// IBM64: load ppc_fp128, ptr %{{.+}}, align 8

// A 64-bit integer and then two 32-bit ones, all from the general registers.
// PPC32-LABEL: define{{.*}} void @scalar(
// PPC32: %[[TMP:.+]] = alloca fp128, align 16
// PPC32-NOT: %fpr
// PPC32: %[[HI:.+]] = load i64, ptr
// PPC32: %[[AT0:.+]] = getelementptr inbounds i8, ptr %[[TMP]], i32 0
// PPC32: store i64 %[[HI]], ptr %[[AT0]], align 16
// PPC32: %[[MID:.+]] = load i32, ptr
// PPC32: %[[AT8:.+]] = getelementptr inbounds i8, ptr %[[TMP]], i32 8
// PPC32: store i32 %[[MID]], ptr %[[AT8]], align 8
// PPC32: %[[LO:.+]] = load i32, ptr
// PPC32: %[[AT12:.+]] = getelementptr inbounds i8, ptr %[[TMP]], i32 12
// PPC32: store i32 %[[LO]], ptr %[[AT12]], align 4
// PPC32: load fp128, ptr %[[TMP]], align 16

// With VSX the value is on the stack, 16-byte aligned.
// VSX32-LABEL: define{{.*}} void @scalar(
// VSX32-NOT: %fpr
// VSX32-NOT: %gpr
// VSX32: %[[AREA:.+]] = getelementptr inbounds nuw %struct.__va_list_tag, ptr %{{.+}}, i32 0, i32 3
// VSX32: call ptr @llvm.ptrmask.p0.i32(ptr %{{.+}}, i32 -16)
// VSX32: load fp128, ptr %{{.+}}, align 16
void scalar(int n, ...) {
  va_list ap;
  va_start(ap, n);
  use(va_arg(ap, long double));
  va_end(ap);
}

// A one-member struct is passed as its member.
// PPC64-LABEL: define{{.*}} void @one_member(
// PPC64-NOT: llvm.ptrmask
// PPC64: call void @llvm.memcpy{{.*}}(ptr align 16 %{{.+}}, ptr align 8 %{{.+}}, i64 16, i1 false)

// 32-bit passes a pointer to the struct, which takes one unaligned word.
// PPC32-LABEL: define{{.*}} void @one_member(
// PPC32: using_overflow:
// PPC32-NOT: llvm.ptrmask
// PPC32: br label

// VSX32-LABEL: define{{.*}} void @one_member(
// VSX32: using_overflow:
// VSX32-NOT: llvm.ptrmask
// VSX32: br label

// VSX64-LABEL: define{{.*}} void @one_member(
// VSX64: call ptr @llvm.ptrmask.p0.i64(ptr %{{.+}}, i64 -16)
void one_member(int n, ...) {
  va_list ap;
  va_start(ap, n);
  use_one(va_arg(ap, struct one));
  va_end(ap);
}

// va_arg of a complex type is not implemented on 32-bit PowerPC.
#ifdef __powerpc64__
// PPC64-LABEL: define{{.*}} void @complex_value(
// PPC64-NOT: llvm.ptrmask
// PPC64: %[[CUR:.+]] = load ptr, ptr %ap
// PPC64: getelementptr inbounds i8, ptr %[[CUR]], i64 32
// PPC64: load fp128, ptr %{{.+}}, align 8
// PPC64: load fp128, ptr %{{.+}}, align 8

// VSX64-LABEL: define{{.*}} void @complex_value(
// VSX64: call ptr @llvm.ptrmask.p0.i64(ptr %{{.+}}, i64 -16)
void complex_value(int n, ...) {
  va_list ap;
  va_start(ap, n);
  use_complex(va_arg(ap, _Complex long double));
  va_end(ap);
}
#endif

// A larger aggregate stays quadword aligned.
// PPC64-LABEL: define{{.*}} void @two_members(
// PPC64: call ptr @llvm.ptrmask.p0.i64(ptr %{{.+}}, i64 -16)
void two_members(int n, ...) {
  va_list ap;
  va_start(ap, n);
  use_two(va_arg(ap, struct two));
  va_end(ap);
}
