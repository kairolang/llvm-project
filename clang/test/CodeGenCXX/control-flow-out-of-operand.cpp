// RUN: %clang_cc1 -triple x86_64-linux-gnu -std=c++17 -fexceptions -fcxx-exceptions -emit-llvm -o - %s | FileCheck %s

struct Tag {};
void *operator new(decltype(sizeof 0), void *, Tag) noexcept;
void operator delete(void *, void *, Tag) noexcept;
struct R {
  int id;
  R(int);
  R(R &&);
  ~R();
};
R make(int);
int use(R &&, int);

// The initializer starts with a branch, to the loop.
// CHECK-LABEL: define {{.*}} @_Z9new_whilebPv(
// CHECK: new.notnull:
// CHECK-NEXT: store i1 true, ptr %cleanup.cond
// CHECK-NEXT: br label %while.cond
// CHECK: while.cond:
R *new_while(bool c, void *mem) {
  return new (mem, Tag{}) R(make(({ while (c) { if (c) break; } 3; })));
}

// The value of the call is live across the destruction of the temporary, which
// the goto runs too. The label has not been emitted at that point.
// CHECK-LABEL: define {{.*}} @_Z12goto_forwardi(
// CHECK: [[CALL:%.*]] = invoke noundef i32 @_Z3useO1Ri(
// CHECK: store i32 [[CALL]], ptr %tmp.exprcleanup
// CHECK: call void @_ZN1RD1Ev(
// CHECK: cleanup.cont:
// CHECK-NEXT: load i32, ptr %tmp.exprcleanup
int goto_forward(int c) {
  int r = use(R(1), ({ if (c) goto out; 2; }));
  return r;
out:
  return 0;
}

// An argument that the callee destroys: its cleanup is inactive after the call,
// and the fixup keeps it. The code after the call continues behind both cleanups.
struct [[clang::trivial_abi]] T {
  int id;
  T(int);
  T(T &&);
  ~T();
};
int take(T, int);
// CHECK-LABEL: define {{.*}} @_Z18goto_past_argumenti(
// CHECK: store i1 false, ptr %cleanup.isactive
// CHECK-NEXT: [[CALL:%.*]] = invoke noundef i32 @_Z4take1Ti(
// CHECK: store i32 [[CALL]], ptr %tmp.exprcleanup
// CHECK: call void @_ZN1RD1Ev(
// CHECK-NEXT: [[ACTIVE:%.*]] = load i1, ptr %cleanup.isactive
// CHECK-NEXT: br i1 [[ACTIVE]], label %cleanup.action, label %cleanup.done
// CHECK: cleanup.cont:
// CHECK-NEXT: load i32, ptr %tmp.exprcleanup
int goto_past_argument(int c) {
  int r = take(T(1), use(R(2), ({ if (c) goto out; 3; })));
  return r;
out:
  return 0;
}
