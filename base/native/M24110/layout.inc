 ; One-time default-map expansion, preserving the original rectangle/list logic.
 ; NEAR noargs, DS=gameDGROUP. Original FAR helper takes(widthDelta,heightDelta).
 ; The init caller has established native mode/palette; shared original7D8C
 ; screen-bound and mouse initialization still execute after native_init returns.
 ; Backend supplies layout_initialized byte outside the audited code interval.
native_layout_init:
    push bp
    mov bp,sp
    sub sp,4
    M24_SAVE_ALL
    push ds
    push es
    cld
    cmp byte [cs:layout_initialized],0
    jne .done
    mov word [ss:bp-4],1572h
    mov ax,cs
    sub ax,02FB3h               ; appendedCS43AA - originalhelperCS13FE
    mov [ss:bp-2],ax
    push word [cs:m24_literal_5]
    push word [cs:m24_literal_6]
    call far [ss:bp-4]
    add sp,4
    mov byte [cs:layout_initialized],1
.done:
    pop es
    pop ds
    M24_RESTORE_ALL
    mov sp,bp
    pop bp
    cld
    ret
