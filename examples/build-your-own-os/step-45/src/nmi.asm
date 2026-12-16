; The entry point for non-maskable interrupts (vector 2), step 45.
;
; An NMI can arrive anywhere: even in the first instructions of another
; interrupt stub, after the CPU entered the kernel but before its swapgs.
; So the test the other stubs use (did we come from user mode?) cannot
; tell which GS base is loaded. This "paranoid entry" looks at GS itself.

bits 64
section .text

global nmi_entry
extern nmi_handler
extern fsgsbase_on                 ; a bool in nmi.c

MSR_GS_BASE equ 0xC0000101

nmi_entry:
    ; We are on this CPU's NMI stack (IST 2). The CPU pushed SS, RSP,
    ; RFLAGS, CS and RIP; gdt.c left a pointer to this CPU's struct cpu in
    ; the slot above them, at the top of the stack.
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    ; 15 registers (120 bytes), then RIP, CS, RFLAGS, RSP, SS (40 bytes):
    ; the struct cpu pointer is at rsp + 160.
    mov rbx, [rsp + 160]

    cmp byte [rel fsgsbase_on], 0
    jne .with_fsgsbase

    ; Without FSGSBASE, user programs cannot change their GS base, which
    ; is 0; the kernel's is a higher-half address, whose top bit is set.
    ; So read the GS base the CPU is using and look at that bit.
    mov ecx, MSR_GS_BASE
    rdmsr                          ; edx:eax = the GS base in use
    mov r13, rdx
    shl r13, 32
    or r13, rax                    ; r13 = the whole GS base, for the report
    xor r12d, r12d                 ; r12 = 0: we did not swapgs
    test edx, edx
    js .gs_ready                   ; top bit set: it is the kernel's already
    swapgs
    mov r12d, 1                    ; remember to swap back
    jmp .gs_ready

.with_fsgsbase:
    ; With FSGSBASE, a program can put any value in its GS base, even a
    ; kernel address, so the top bit proves nothing. Save the GS base,
    ; whatever it is, and load the kernel's (this CPU's struct cpu).
    rdgsbase r12                   ; r12 = what to restore
    mov r13, r12                   ; r13 = the same, for the report
    wrgsbase rbx

.gs_ready:
    mov rdi, rsp                   ; argument 1: the saved registers and frame
    mov rsi, r13                   ; argument 2: the GS base that was loaded
    cld
    call nmi_handler               ; r12 and r13 survive: C saves them

    cmp byte [rel fsgsbase_on], 0
    jne .restore_base
    test r12, r12
    jz .done
    swapgs                         ; we swapped on the way in
    jmp .done
.restore_base:
    wrgsbase r12                   ; put back exactly what was there
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    iretq                          ; also lets the next NMI in
