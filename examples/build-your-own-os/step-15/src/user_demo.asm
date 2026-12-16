; A tiny program that runs in user mode and asks the kernel for help with
; system calls: put the call number in rax, the arguments in rdi and rsi,
; then "int 0x80". The kernel copies these bytes to a user page, so the code
; only uses relative addresses ("rel").

bits 64
section .rodata
global user_demo_start
global user_demo_end

SYS_EXIT  equ 0
SYS_WRITE equ 1
SYS_SLEEP equ 2

user_demo_start:
    mov r12, 3                      ; say hello 3 times
.again:
    mov rax, SYS_WRITE
    lea rdi, [rel hello]            ; the text
    mov rsi, hello_length           ; its length
    int 0x80
    mov rax, SYS_SLEEP
    mov rdi, 500                    ; wait half a second
    int 0x80
    dec r12
    jnz .again

    ; Try to trick the kernel into printing its own memory.
    mov rax, SYS_WRITE
    mov rdi, 0xffffffff80000000     ; the start of the kernel
    mov rsi, 16
    int 0x80
    cmp rax, -1                     ; -1 means the kernel refused
    jne .done
    mov rax, SYS_WRITE
    lea rdi, [rel refused]
    mov rsi, refused_length
    int 0x80

.done:
    mov rax, SYS_EXIT
    mov rdi, 0                      ; exit code 0: all went well
    int 0x80

hello:          db "Hello from user mode!", 10
hello_length    equ $ - hello
refused:        db "The kernel refused to print its own memory.", 10
refused_length  equ $ - refused
user_demo_end:
