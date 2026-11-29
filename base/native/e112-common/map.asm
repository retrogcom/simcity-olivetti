; E1.12 main-map column scan. Same stack frame and dirty-cache convention
; as the original. STRIDE is read again after every rendering callback.
bits 16
cpu 8086
org 0
    mov di,[bp-0ah]                ; previous world word
    les bx,[bp-1ah]                ; current cache word
    cmp word [bp-0eh],0
    jne column
    jmp near finish
column:
    mov es,[5976h]
    mov ax,[es:29c2h]
    mov [bp-4],ax
    mov es,[597eh]
    mov dx,[es:29e6h]
    or ax,ax
    jz end_column
    mov es,[5980h]
    mov cx,[es:2b54h]
    mov es,[bp-18h]
cell:
    add di,2
    mov ax,[di]
    mov si,ax
    and si,03ffh
    cmp si,4
    ja resolved
    cmp si,3
    jb resolved
    mov si,2
resolved:
    test ah,0ch
    jz compare_tile
    call resolver
compare_tile:
    cmp [es:bx],si
    je next_cell
    push bx
    push di
    push dx
    mov ax,[bp-0ch]
tile_call:
    call TILE_SEG:TILE_OFF
    pop dx
    pop di
    pop bx
    ; A custom draw callback may have changed the tile step or its owner.
    mov es,[5980h]
    mov cx,[es:2b54h]
    mov es,[bp-18h]
    mov [es:bx],si
next_cell:
    add dx,cx
    add bx,2
    dec word [bp-4]
    jnz cell
end_column:
    mov es,[5982h]
    mov ax,[es:2b52h]
    add [bp-0ch],ax
    mov ax,[bp-10h]
    shl ax,1
    add di,ax
    mov ax,[bp-12h]
    shl ax,1
    add bx,ax
    dec word [bp-0eh]
    jz .finished
    jmp near column
.finished:
    jmp near finish
; AX is the world word, SI the normalized tile ID. Keep the scan registers
; live. Only the power indicator and table lookups need another segment/index.
resolver:
    test ah,4
    jz .animate
    test ah,80h
    jnz .animate
    push es
    mov es,[5970h]
    cmp word [es:4a18h],0
    pop es
    je .animate
    test byte [1a86h],2
    jz .return
    mov si,033bh
.return:
    ret
.animate:
    test ah,8
    jz .return
    mov ax,si
    and ax,0ff0h
    cmp ax,50h
    je .traffic
    cmp ax,90h
    je .traffic
    cmp ax,30h
    je .water
    cmp si,374h
    jae .high
    cmp si,35ch
    jae .advance_world
    cmp si,340h
    jb .return
    cmp si,354h
    jb .table_mask
    mov ax,si
    add al,[1a86h]
    add al,4
    and ax,7
    add ax,354h
    mov si,ax
    ret
.traffic:
    mov al,[1a86h]
    and ax,3
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    add si,ax
    ret
.water:
    mov ax,si
    add al,[1a86h]
    and si,38h
    cmp si,38h
    je .eight
    and ax,3
    add si,ax
    ret
.eight:
    and ax,7
    add si,ax
    ret
.high:
    cmp si,3a4h
    jb .four
    cmp si,3b3h
    ja .four
    lea ax,[si+4]
    xor al,[1a86h]
    and ax,7
    sub si,4
    xor si,ax
    add si,4
    ret
.four:
    mov ax,si
    xor al,[1a86h]
    and ax,3
    xor si,ax
    ret
.advance_world:
    push bx
    mov bx,si
    shl bx,1
    mov si,[bx+1408h]
    mov ax,[di]
    and ax,0fc00h
    or ax,si
    mov [di],ax
    pop bx
    ret
.table_mask:
    push bx
    mov bx,si
    shl bx,1
    mov bx,[bx+1408h]
    dec bx
    mov ax,[1a86h]
    add ax,si
    and ax,bx
    not bx
    and si,bx
    add si,ax
    pop bx
    ret
    times (0a1ach-09fe4h)-($-$$) db 90h
finish:
