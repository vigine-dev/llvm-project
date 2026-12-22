// @Req:REQ_LLVM_asan_002 @TC:LLVM_asan_0002 @Defect:llvm-windows-asan-return-from-catch
// Scenario: A function that returns from inside a catch block ends as it does without the sanitizer
// XFAIL: *
// RUN: %clangxx_asan %s -o %t && %env_asan_opts=detect_stack_use_after_return=1 %run %t 2>&1 | FileCheck %s
// CHECK: returned from the catch
// CHECK-NOT: AddressSanitizer

// The local of the try is destroyed on the way to the handler, inside the
// function; the outer one after the handler returned.

#include <cstdio>

int Destroyed = 0;

struct Local {
  int Value;
  explicit Local(int Value) : Value(Value) {}
  ~Local() { Destroyed += Value; }
};

int returnsFromTheCatch() {
  Local Outer(1);
  try {
    Local Inner(2);
    throw 1;
  } catch (...) {
    return 7;
  }
}

int main() {
  if (returnsFromTheCatch() != 7 || Destroyed != 3)
    return 1;
  puts("returned from the catch");
  return 0;
}
