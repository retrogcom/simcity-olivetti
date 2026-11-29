 ; Aligned 8px COPY glyph with the original inversion opcode active.
 ; (~source) OR ((~source) AND pattern) == ~source, for every pattern byte.
copy_inverse8:
    cmp word [ss:bp+14],8
    jne .no
    mov ax,[ss:bp+6]
    test ax,7
    jnz .no
    cmp ax,632
    ja .no
    mov dx,[ss:bp+16]
    or dx,dx
    jle .no
    mov bx,[ss:bp+8]
    mov cx,bx
    add cx,dx
    jc .no
    cmp cx,398
    ja .no
    mov cx,[012Ah]
    or cx,[012Ch]
    jnz .no
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .no
    mov es,[cs:graphics_seg]
    cmp word [es:01DADh],0D0F6h
    jne .no
    cmp word [es:01DB4h],0C022h
    jne .no
    mov si,[ss:bp+10]
    mov cx,si
    add cx,dx
    jc .no
    mov cx,[ss:bp+12]
    cmp cx,9000h
    jae .no
    shl bx,1
    mov di,[bx+013Ch]
    shr ax,1
    shr ax,1
    shr ax,1
    add di,ax
    mov ds,cx
    mov ax,0B800h
    mov es,ax
.row:
    lodsb
    not al
    mov [es:di],al
    add di,2000h
    jns .bank
    add di,8050h
.bank:
    dec dx
    jnz .row
    stc
    ret
.no:
    clc
    ret
