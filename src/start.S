.syntax unified
.arm
.global _start
.type _start,%function
_start:
 mov fp,#0
 mov lr,#0
 ldmia sp!,{r1}
 mov r2,sp
 bic sp,sp,#7
 sub sp,sp,#16
 mov r3,#0
 str r3,[sp]
 str r3,[sp,#4]
 str sp,[sp,#8]
 ldr r0,=main
 bl __uClibc_main
1: b 1b
.section .note.GNU-stack,"",%progbits
