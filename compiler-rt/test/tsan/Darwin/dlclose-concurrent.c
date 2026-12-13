// The runtime walks the loaded images after every dlopen and dlclose. A thread
// that unloads an image while another one walks them must not crash it.

// RUN: %clang %s -DLIBRARY -dynamiclib -o %t.0.dylib
// RUN: cp %t.0.dylib %t.1.dylib
// RUN: cp %t.0.dylib %t.2.dylib
// RUN: cp %t.0.dylib %t.3.dylib
// RUN: %clang_tsan %s -o %t
// RUN: %run %t %t.0.dylib %t.1.dylib %t.2.dylib %t.3.dylib 2>&1 | FileCheck %s

#ifdef LIBRARY

int LibraryValue(void) { return 1; }

#else

#  include <dlfcn.h>
#  include <pthread.h>
#  include <stdio.h>

enum { kThreads = 4, kRounds = 400 };

static void *LoadAndUnload(void *path) {
  for (int round = 0; round < kRounds; ++round) {
    void *handle = dlopen((const char *)path, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
      fprintf(stderr, "%s\n", dlerror());
      return path;
    }
    dlclose(handle);
  }
  return 0;
}

int main(int argc, char *argv[]) {
  pthread_t threads[kThreads];
  for (int thread = 0; thread < kThreads; ++thread)
    pthread_create(&threads[thread], 0, LoadAndUnload, argv[1 + thread]);
  int failures = 0;
  for (int thread = 0; thread < kThreads; ++thread) {
    void *failed = 0;
    pthread_join(threads[thread], &failed);
    failures += failed != 0;
  }
  fprintf(stderr, "DONE %d\n", failures);
  return failures;
}

#endif

// CHECK-NOT: ThreadSanitizer
// CHECK: DONE 0
