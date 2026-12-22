# REQUIRES: aarch64
# XFAIL: *
# @Req:REQ_LLVM_lld_001 @TC:LLVM_lld_0001 @Defect:lld-function-sanitizer-eh-frame
# Scenario: The unwind entry of a function with a sanitizer prefix starts at its symbol, not at its atom
#   Given an object whose function has 8 prefix bytes before its alt-entry symbol and a try range
#   When ld64.lld links it
#   Then the FDE of the function starts at the address of the symbol
#   And its compact unwind entry starts at the same address

# RUN: rm -rf %t && mkdir %t
# RUN: llvm-mc -filetype=obj -triple=arm64-apple-macos11.0 %s -o %t/prefix.o
# RUN: %lld -arch arm64 -dylib -lSystem -lc++ %t/prefix.o -o %t/prefix.dylib
# RUN: llvm-objdump --macho --syms --dwarf=frames %t/prefix.dylib | FileCheck %s --check-prefix=FRAME
# RUN: llvm-objdump --macho --syms --unwind-info %t/prefix.dylib | FileCheck %s --check-prefix=COMPACT

# FRAME: [[#%x,FRAMED:]] g{{ +}}F __TEXT,__text _framed
# FRAME: FDE {{.*}} pc=[[#%.8x,FRAMED]]...

## Encoding 3 of arm64 says "see the FDE": the entry of _framed. _compact has no FDE.
# COMPACT-DAG: [[#%x,FRAMED:]] g{{ +}}F __TEXT,__text _framed
# COMPACT-DAG: [[#%x,COMPACT:]] g{{ +}}F __TEXT,__text _compact
# COMPACT: Second level index[0]
# COMPACT: function offset=0x[[#%.8x,FRAMED]], encoding[{{[0-9]+}}]=0x{{[0-9a-f]}}3
# COMPACT: function offset=0x[[#%.8x,COMPACT]], encoding[{{[0-9]+}}]=0x02002000

.section __TEXT,__text,regular,pure_instructions

## The bytes -fsanitize=function lays before a function: a mark and the hash of its type.
.p2align 2
l_before_framed:
.long 0xc105cafe
.long 0x35f23ebc
.globl _framed
.alt_entry _framed
_framed:
Lframed_begin:
  .cfi_startproc
  .cfi_personality 155, ___gxx_personality_v0
  .cfi_lsda 16, Lframed_table
  .cfi_def_cfa_offset 16
  ## An escape has no compact form, so the function keeps its FDE.
  .cfi_escape 0x2e, 0x10
Lframed_try:
  bl _framed
Lframed_try_end:
  ret
Lframed_pad:
  ret
  .cfi_endproc

.p2align 2
l_before_compact:
.long 0xc105cafe
.long 0x35f23ebc
.globl _compact
.alt_entry _compact
_compact:
  .cfi_startproc
  .cfi_def_cfa_offset 32
  ret
  .cfi_endproc

.section __TEXT,__gcc_except_tab
.p2align 2
Lframed_table:
.byte 255
.byte 255
.byte 1
.uleb128 Lframed_sites_end-Lframed_sites
Lframed_sites:
.uleb128 Lframed_try-Lframed_begin
.uleb128 Lframed_try_end-Lframed_try
.uleb128 Lframed_pad-Lframed_begin
.byte 0
Lframed_sites_end:

.subsections_via_symbols
