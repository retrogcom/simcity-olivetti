; Clipped/unsupported City Form fallback. DS is the world segment saved
; by A221. BX and DI advance along the cache and world in matching order.
bits 16
cpu 8086
org 0
    mov di,[bp-1ah]
    les bx,[bp-12h]
    add bx,2
    mov word [bp-4],120
    mov es,[5986h]
    mov ax,[es:2ae0h]
    mov [bp-0ah],ax
column:
    mov es,[5986h]
    mov ax,[es:2adeh]
    mov [bp-8],ax
    mov es,[bp-10h]
    mov cx,100
cell:
    mov ax,[di]
    and ax,03ffh
    cmp [es:bx],ax
    je next_cell
    mov [es:bx],ax
    push bx
    push di
    push cx
    push word [2b4ah]
    push word [2b4ch]
    imul word [2b4eh]
    mov es,[5984h]
    add ax,[es:0ef40h]
    push word [es:0ef42h]
    push ax
    push word [bp-8]
    push word [bp-0ah]
    call far [0cd42h]
    add sp,12
    pop cx
    pop di
    pop bx
    mov es,[bp-10h]
next_cell:
    add di,2
    add bx,2
    mov ax,[2b4ah]
    add [bp-8],ax
    loop cell
    mov ax,[2b4ch]
    add [bp-0ah],ax
    dec word [bp-4]
    jnz column
    jmp near (0a3c0h-0a29bh)
