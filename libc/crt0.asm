extern main
extern exit
global _start
_start:
    xor ebp, ebp
    mov rdi, [rsp]      ; argc
    lea rsi, [rsp + 8]  ; argv
    and rsp, -16

    call main

    mov edi, eax
    call exit