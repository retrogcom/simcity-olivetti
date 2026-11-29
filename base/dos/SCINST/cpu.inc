; Preserve FLAGS and all registers except AX. The high FLAGS nibble is
; fixed on the 8086/8088/186 and can be cleared in 286+ real mode.
is_pre286:
    pushf
    pushf
    pop ax
    and ax,0fffh
    push ax
    popf
    pushf
    pop ax
    popf
    and ax,0f000h
    ret
