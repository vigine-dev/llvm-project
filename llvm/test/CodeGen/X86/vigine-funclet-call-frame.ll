; XFAIL: *
; @Req:REQ_LLVM_x86_001 @TC:LLVM_x86_0001 @Defect:llvm-windows-funclet-call-frame
; Scenario: A catch block of a function with a dynamic stack allocation makes its call within the frame its unwind codes tell
;   Given a function that takes stack memory outside its entry block and calls from inside a catch
;   When it is compiled for Windows x64
;   Then the catch funclet moves its stack pointer only in its prologue and its epilogue
; RUN: llc -mtriple=x86_64-pc-windows-msvc < %s | FileCheck %s

; The unwinder takes the stack pointer of a funclet from its unwind codes alone:
; a move after the prologue makes it read the return address at a wrong place,
; and an exception thrown by the call never finds its handler.

; CHECK-LABEL: .seh_proc "?catch$
; CHECK:       .seh_stackalloc 32
; CHECK:       .seh_endprologue
; CHECK-NOT:   subq {{.*}}, %rsp
; CHECK:       callq may_throw
; CHECK-NOT:   addq {{.*}}, %rsp
; CHECK:       .seh_startepilogue
; CHECK-NEXT:  addq $32, %rsp

declare void @may_throw()
declare void @use(ptr)
declare i32 @__CxxFrameHandler3(...)

define void @takes_stack_in_a_branch(i1 %asked) personality ptr @__CxxFrameHandler3 {
entry:
  br i1 %asked, label %take, label %go

take:
  %kept = alloca i8, i64 64, align 16
  call void @use(ptr %kept)
  br label %go

go:
  invoke void @may_throw()
          to label %done unwind label %dispatch

dispatch:
  %switch = catchswitch within none [label %catch] unwind to caller

catch:
  %pad = catchpad within %switch [ptr null, i32 64, ptr null]
  call void @may_throw() [ "funclet"(token %pad) ]
  catchret from %pad to label %done

done:
  ret void
}
