//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "__cxxabi_config.h"
#include "cxxabi.h"

// Tell the implementation that we're building the actual implementation
// (and not testing it)
#define BUILDING_CXA_GUARD
#include "cxa_guard_impl.h"

/*
    This implementation must be careful to not call code external to this file
    which will turn around and try to call __cxa_guard_acquire reentrantly.
    For this reason, the headers of this file are as restricted as possible.
    Previous implementations of this code for __APPLE__ have used
    std::__libcpp_mutex_lock and the abort_message utility without problem. This
    implementation also uses std::__libcpp_condvar_wait which has tested
    to not be a problem.
*/

namespace __cxxabiv1 {

#if defined(_LIBCXXABI_GUARD_ABI_ARM)
using guard_type = uint32_t;
#else
using guard_type = uint64_t;
#endif

#if defined(__APPLE__) && !__has_feature(thread_sanitizer)
// ThreadSanitizer on Darwin intercepts the guard only in the system libc++abi; this copy lives
// in our own libc++, so it tells a ThreadSanitizer runtime loaded in the process about the guard
// itself. The hooks are weak and looked up at run time: without the runtime they are null.
extern "C" void guard_tsan_acquire(void*) __asm__("___tsan_acquire") __attribute__((weak_import));
extern "C" void guard_tsan_release(void*) __asm__("___tsan_release") __attribute__((weak_import));
static void announce_guard_acquired(void* guard_object) {
  if (&guard_tsan_acquire != nullptr)
    guard_tsan_acquire(guard_object);
}
static void announce_guard_released(void* guard_object) {
  if (&guard_tsan_release != nullptr)
    guard_tsan_release(guard_object);
}
#else
static void announce_guard_acquired(void*) {}
static void announce_guard_released(void*) {}
#endif

extern "C"
{
_LIBCXXABI_FUNC_VIS int __cxa_guard_acquire(guard_type* raw_guard_object) {
  SelectedImplementation imp(raw_guard_object);
  const int must_initialise = static_cast<int>(imp.cxa_guard_acquire());
  if (must_initialise == 0)
    announce_guard_acquired(raw_guard_object);
  return must_initialise;
}

_LIBCXXABI_FUNC_VIS void __cxa_guard_release(guard_type *raw_guard_object) {
  SelectedImplementation imp(raw_guard_object);
  announce_guard_released(raw_guard_object);
  imp.cxa_guard_release();
}

_LIBCXXABI_FUNC_VIS void __cxa_guard_abort(guard_type *raw_guard_object) {
  SelectedImplementation imp(raw_guard_object);
  imp.cxa_guard_abort();
}
} // extern "C"

}  // __cxxabiv1
