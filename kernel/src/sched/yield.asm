global sched_yield

sched_yield:
    push rbp
    mov rbp, rsp
    
    pushf
    sti
    
    int 0x20
    
    popf
    pop rbp
    ret