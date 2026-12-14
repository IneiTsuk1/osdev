; A tiny program that runs in user mode. The kernel copies these bytes to
; a user page, so the code must not depend on where it is (it only uses
; relative jumps).

bits 64
section .rodata
global user_demo_start
global user_demo_end

user_demo_start:
    mov rcx, 200000000      ; count down from 200 million: a few seconds of work
.loop:
    dec rcx
    jnz .loop
    hlt                     ; a privileged instruction: not allowed in ring 3
user_demo_end:
