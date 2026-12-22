// @Req:REQ_LLVM_asan_001 @TC:LLVM_asan_0001 @Defect:llvm-windows-asan-rethrow
// Scenario: A program that throws from inside a catch block ends as it does without the sanitizer
// XFAIL: *
// RUN: %clangxx_asan %s -o %t && %run %t 2>&1 | FileCheck %s
// CHECK: caught the second
// CHECK-NOT: AddressSanitizer

#include <cstdio>

void throwsTheSecond() {
  try {
    throw 1;
  } catch (...) {
    throw 2;
  }
}

int main() {
  try {
    throwsTheSecond();
  } catch (int second) {
    puts(second == 2 ? "caught the second" : "caught another");
    return 0;
  }
  return 1;
}
