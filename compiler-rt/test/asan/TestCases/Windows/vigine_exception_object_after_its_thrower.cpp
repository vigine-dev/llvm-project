// @Req:REQ_LLVM_asan_003 @TC:LLVM_asan_0003 @Defect:llvm-windows-asan-exception-object
// Scenario: A handler reads the exception that a function called from the try block threw
// XFAIL: *
// RUN: %clangxx_asan %s -o %t && %env_asan_opts=detect_stack_use_after_return=1 %run %t 2>&1 | FileCheck %s
// CHECK: caught 36
// CHECK: done
// CHECK-NOT: AddressSanitizer

// On Windows the object of an exception lives in the frame that threw it until
// the last handler of it ends, so that frame is not gone for the handler.

#include <cstdio>

struct Told
{
    int words[8]{1, 2, 3, 4, 5, 6, 7, 8};
    ~Told() { sum(); }
    __declspec(noinline) int sum() const
    {
        int all = 0;
        for (const volatile int &one : words)
            all += one;
        return all;
    }
};
struct Guard { ~Guard() { std::puts("guard gone"); } };
__declspec(noinline) void thrower()
{
    Guard guard;
    throw Told{};
}
int main()
{
    try
    {
        thrower();
    } catch (const Told &told)
    {
        std::printf("caught %d\n", told.sum());
    }
    std::puts("done");
    return 0;
}
