 ; Original PPF loader supplies one 320-byte I/R/G/B row at SS:BP-196h.
 ; Render to native one-bit memory, stretch 350 source rows to 398 display rows.
 ; No retained picture buffer and no extra heap allocation.
native_picture_row:
    pusha
    push ds
    push es
    cld
    call cursor_flush
    cmp si,350
    jae .done
    mov ax,si
    mov cx,398
    mul cx
    add ax,349
    adc dx,0
    mov cx,350
    div cx
    push ax
    mov ax,si
    inc ax
    mov cx,398
    mul cx
    add ax,349
    adc dx,0
    mov cx,350
    div cx
    mov dx,ax
    pop bx
    lea si,[bp-196h]
    mov ax,0B800h
    mov es,ax
.row:
    push bx
    push dx
    push si
    mov ax,bx
    and ax,3
    mov di,ax
    mov cl,13
    shl di,cl
    shr bx,1
    shr bx,1
    mov cx,80
    xchg ax,bx
    mul cx
    add di,ax
    shl bx,1
    call word [cs:picture_procs+bx]
    pop si
    pop dx
    pop bx
    inc bx
    cmp bx,dx
    jb .row
.done:
    pop es
    pop ds
    popa
    inc si
    cld
    retf
%include "picture_logic.inc"
