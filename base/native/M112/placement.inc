; Only the main-map tool-outline call at F10C uses this handler.
; Original XOR toggles the outline on/off. Save only its two-pixel perimeter
; so a black outer / white inner border can restore the exact background.
; Maximum 128x128: 1008 bits (126 bytes); no heap or full rectangle buffer.
native_placement_border:
    EGC_ENTER 4
    cmp byte [cs:placement_active],0
    jne .restore
    cmp word [ss:bp+14],2
    jne .fallback
    mov ax,[ss:bp+6]
    mov dx,[ss:bp+8]
    mov bx,[ss:bp+10]
    mov cx,[ss:bp+12]
    cmp ax,639
    ja .fallback
    cmp dx,397
    ja .fallback
    cmp bx,639
    ja .fallback
    cmp cx,397
    ja .fallback
    mov si,bx
    sub si,ax
    cmp si,3
    jb .fallback
    cmp si,127
    ja .fallback
    mov si,cx
    sub si,dx
    cmp si,3
    jb .fallback
    cmp si,127
    ja .fallback
    cmp word [012Ah],0
    jne .fallback
    cmp word [012Ch],0
    jne .fallback
    call mono_clip_covers
    jnc .fallback
    call cursor_flush
    mov [cs:placement_left],ax
    mov [cs:placement_top],dx
    mov [cs:placement_right],bx
    mov [cs:placement_bottom],cx
    push cs
    pop es
    mov di,placement_bits
    mov cx,64
    xor ax,ax
    cld
    rep stosw
.restore:
    mov ax,0B800h
    mov es,ax
    mov si,placement_bits
    mov bh,80h
    mov dx,[cs:placement_top]
.row:
    mov di,dx
    shl di,1
    mov di,[ss:di+013Ch]
    mov [ss:bp-2],di
    mov cx,[cs:placement_left]
.pixel:
    mov di,cx
    shr di,1
    shr di,1
    shr di,1
    add di,[ss:bp-2]
    push cx
    and cl,7
    mov al,80h
    shr al,cl
    pop cx
    mov ah,[es:di]
    cmp byte [cs:placement_active],0
    jne .read_saved
    test ah,al
    jz .saved
    or [cs:si],bh
.saved:
    ; Exterior black, adjacent interior white, irrespective of tree pattern.
    cmp cx,[cs:placement_left]
    je .black
    cmp cx,[cs:placement_right]
    je .black
    cmp dx,[cs:placement_top]
    je .black
    cmp dx,[cs:placement_bottom]
    je .black
    jmp .white
.read_saved:
    test [cs:si],bh
    jnz .white
.black:
    not al
    and ah,al
    jmp .write
.white:
    or ah,al
.write:
    mov [es:di],ah
    ror bh,1
    jnc .advance
    inc si
.advance:
    inc cx
    mov ax,[cs:placement_top]
    inc ax
    cmp dx,ax
    jle .next_x
    mov ax,[cs:placement_bottom]
    dec ax
    cmp dx,ax
    jge .next_x
    mov ax,[cs:placement_left]
    add ax,2
    cmp cx,ax
    jne .next_x
    mov cx,[cs:placement_right]
    dec cx
.next_x:
    cmp cx,[cs:placement_right]
    jle .pixel
    inc dx
    cmp dx,[cs:placement_bottom]
    jle .row
    xor byte [cs:placement_active],1
    EGC_EXIT
.fallback:
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
    jmp far [cs:original_placement_border]
