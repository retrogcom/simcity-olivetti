; Original PPF loader supplies an 80-byte mono or 320-byte colour row.
; Render to native one-bit memory, stretch 350 source rows to 398 display rows.
; No retained picture buffer and no extra heap allocation.
native_picture_row:
    pusha
    push ds
    push es
    cld
    call cursor_flush
    cmp si,[cs:picture_height]
    jae .done
    mov ax,si
    mov cx,398
    mul cx
    mov cx,[cs:picture_height]
    dec cx
    add ax,cx
    adc dx,0
    inc cx
    div cx
    push ax
    mov ax,si
    inc ax
    mov cx,398
    mul cx
    mov cx,[cs:picture_height]
    dec cx
    add ax,cx
    adc dx,0
    inc cx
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
    cmp byte [cs:picture_mono],0
    je .colour
    push ss
    pop ds
    mov cx,40
    rep movsw
    jmp .copied
.colour:
    shl bx,1
    call word [cs:picture_procs+bx]
.copied:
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
