 ; Aligned opaque bitmap paths. The mask variant also requires COPY and zero
 ; monochrome background/inversion state; other ROPs use the original engine.
native_image:
    call cursor_touch_image
    EGC_ENTER 2
    call copy_aligned
    jc .done
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
    jmp far [cs:original_image]
.done:
    EGC_EXIT
native_mask:
    call cursor_touch_image
    cmp word [0128h],0
    jne .nonzero
    EGC_ENTER 2
    cmp word [0128h],0
    jne .fallback
    mov es,[cs:graphics_seg]
    cmp word [es:01D6Eh],0C022h
    jne .fallback
    call copy_tiny3
    jc .done
    call copy_aligned
    jc .done
.fallback:
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
.plain:
    jmp far [cs:original_mask]
.nonzero:
    test byte [0128h],80h
    jz .plain
.inverse:
    EGC_ENTER 2
    call copy_inverse8
    jnc .fallback
.done:
    EGC_EXIT
copy_aligned:
    mov ax,[ss:bp+6]
    test ax,7
    jnz .no
    mov bx,[ss:bp+14]
    test bx,7
    jnz .no
    or bx,bx
    jle .no
    add ax,bx
    jc .no
    cmp ax,640
    ja .no
    mov dx,[ss:bp+16]
    or dx,dx
    jle .no
    mov ax,[ss:bp+8]
    add ax,dx
    jc .no
    cmp ax,398
    ja .no
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .no
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .no
    shr bx,1
    shr bx,1
    shr bx,1
    mov [ss:bp-2],bx
    mov ax,bx
    mul dx
    or dx,dx
    jnz .no
    add ax,[ss:bp+10]
    jc .no
    mov dx,[ss:bp+12]
    cmp dx,9000h
    jae .no
    mov cx,ax
    shr cx,1
    shr cx,1
    shr cx,1
    shr cx,1
    add cx,dx
    cmp cx,0A000h
    jae .no
    mov si,[ss:bp+10]
    mov ds,dx
    mov dx,[ss:bp+16]
    mov ax,[ss:bp+6]
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[ss:bp+8]
    shl bx,1
    mov di,0B800h
    mov es,di
.row:
    mov di,[ss:bx+013Ch]
    add di,ax
    mov cx,[ss:bp-2]
    shr cx,1
    rep movsw
    jnc .even
    movsb
.even:
    add bx,2
    dec dx
    jnz .row
    stc
    ret
.no:
    clc
    ret

 ; Wide COPY pattern rectangles: masked edges, pure word stores in the middle.
 ; Original routines remain responsible for clipping and non-COPY fill variants.
native_fill:
    push bp
    mov bp,sp
    call cursor_touch_rect
    push ax
    mov ax,[ss:bp+10]
    sub ax,[ss:bp+6]
    jns .span_positive
    neg ax
.span_positive:
    cmp ax,5
    jne .wide
    call fill_six
    jnc .wide
    pop ax
    pop bp
    retf
.wide:
    cmp ax,15
    pop ax
    pop bp
    jb .plain
    EGC_ENTER 14
    mov es,[cs:graphics_seg]
    cmp word [es:1B6Dh],0C022h
    jne .fallback
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .fallback
    mov ax,[ss:bp+6]
    mov bx,[ss:bp+10]
    cmp ax,bx
    jbe .xorder
    xchg ax,bx
.xorder:
    cmp bx,639
    ja .fallback
    mov cx,bx
    sub cx,ax
    cmp cx,15
    jb .fallback
    mov dx,[ss:bp+8]
    mov si,[ss:bp+12]
    cmp dx,si
    jbe .yorder
    xchg dx,si
.yorder:
    cmp si,397
    ja .fallback
    sub si,dx
    inc si
    mov [ss:bp-8],si
    shl dx,1
    mov [ss:bp-2],dx
    mov cx,ax
    and cx,7
    mov dl,0FFh
    shr dl,cl
    mov cx,bx
    and cx,7
    xor cx,7
    mov dh,0FFh
    shl dh,cl
    mov [ss:bp-12],dx
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-4],ax
    shr bx,1
    shr bx,1
    shr bx,1
    sub bx,ax
    inc bx
    mov [ss:bp-6],bx
    mov ax,[ss:bp+14]
    and ax,70h
    mov [ss:bp-10],ax
    mov ax,0B800h
    mov es,ax
.row:
    mov si,[ss:bp-2]
    mov di,[si+013Ch]
    add di,[ss:bp-4]
    and si,6
    add si,[ss:bp-10]
    mov al,[si+0562h]
    mov ah,al
    mov dx,[ss:bp-12]
    mov bx,[ss:bp-6]
    cmp dl,0FFh
    je .left_done
    call .edge
    dec bx
.left_done:
    cmp dh,0FFh
    je .middle
    dec bx
.middle:
    mov cx,bx
    shr cx,1
    rep stosw
    jnc .middle_even
    stosb
.middle_even:
    cmp dh,0FFh
    je .right_done
    mov dl,dh
    call .edge
.right_done:
    add word [ss:bp-2],2
    dec word [ss:bp-8]
    jnz .row
    EGC_EXIT
.edge:
    push ax
    mov ah,[es:di]
    mov cl,dl
    not cl
    and ah,cl
    and al,dl
    or al,ah
    stosb
    pop ax
    ret
.fallback:
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
.plain:
    jmp far [cs:original_fill]
 ; Stock City Form records: exactly three rows of three high bits, COPY only.
copy_tiny3:
    cmp word [ss:bp+14],3
    jne .no
    cmp word [ss:bp+16],3
    jne .no
    mov ax,[ss:bp+6]
    cmp ax,637
    ja .no
    mov dx,[ss:bp+8]
    cmp dx,395
    ja .no
    mov bx,[012Ah]
    or bx,[012Ch]
    jnz .no
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .no
    mov si,[ss:bp+10]
    cmp si,0FFFCh
    ja .no
    mov bx,[ss:bp+12]
    cmp bx,9000h
    jae .no
    mov cx,ax
    and cx,7
    shr ax,1
    shr ax,1
    shr ax,1
    mov di,dx
    shl di,1
    mov di,[di+013Ch]
    add di,ax
    mov ds,bx
    mov ax,0B800h
    mov es,ax
    mov bx,00E0h
    ror bx,cl
    not bx
    mov dx,3
    cmp cl,5
    jbe .byte_row
    mov [ss:bp-2],dx
    jmp .word_row
.byte_row:
    lodsb
    and al,0E0h
    shr al,cl
    mov ah,[es:di]
    and ah,bl
    or al,ah
    mov [es:di],al
    add di,2000h
    jns .byte_next
    add di,8050h
.byte_next:
    dec dx
    jnz .byte_row
    stc
    ret
.word_row:
    lodsb
    and al,0E0h
    xor ah,ah
    ror ax,cl
    mov dx,[es:di]
    and dx,bx
    or ax,dx
    mov [es:di],ax
    add di,2000h
    jns .word_next
    add di,8050h
.word_next:
    dec word [ss:bp-2]
    jnz .word_row
    stc
    ret
.no:
    clc
    ret
 ; Six-by-six thematic cells. Rows 0/4 and 1/5 share pattern and bank.
 ; BP is the public FAR frame; caller has saved AX. CF means painted.
fill_six:
    pusha
    push es
    mov ax,[ss:bp+6]
    cmp ax,634
    ja .no
    mov bx,[ss:bp+10]
    sub bx,ax
    cmp bx,5
    jne .no
    mov dx,[ss:bp+8]
    cmp dx,392
    ja .no
    mov bx,[ss:bp+12]
    sub bx,dx
    cmp bx,5
    jne .no
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .no
    mov es,[cs:graphics_seg]
    cmp word [es:1B6Dh],0C022h
    jne .no
    mov cx,ax
    and cx,7
    shr ax,1
    shr ax,1
    shr ax,1
    mov di,dx
    shl di,1
    mov di,[di+013Ch]
    add di,ax
    and dx,3
    shl dx,1
    mov si,[ss:bp+14]
    and si,70h
    add si,dx
    mov bx,00FCh
    ror bx,cl
    mov ax,0B800h
    mov es,ax
    cmp cl,2
    ja .words
    mov cx,4
.byte_row:
    mov al,[si+0562h]
    and al,bl
    mov ah,[es:di]
    not bl
    and ah,bl
    not bl
    or ah,al
    mov [es:di],ah
    cmp cx,3
    jb .byte_next
    mov ah,[es:di+80]
    not bl
    and ah,bl
    not bl
    or ah,al
    mov [es:di+80],ah
.byte_next:
    add si,2
    and si,0FFF7h
    add di,2000h
    jns .byte_bank
    add di,8050h
.byte_bank:
    loop .byte_row
    jmp .yes
.words:
    mov cx,4
.word_row:
    mov al,[si+0562h]
    mov ah,al
    and ax,bx
    mov dx,[es:di]
    not bx
    and dx,bx
    not bx
    or dx,ax
    mov [es:di],dx
    cmp cx,3
    jb .word_next
    mov dx,[es:di+80]
    not bx
    and dx,bx
    not bx
    or dx,ax
    mov [es:di+80],dx
.word_next:
    add si,2
    and si,0FFF7h
    add di,2000h
    jns .word_bank
    add di,8050h
.word_bank:
    loop .word_row
.yes:
    pop es
    popa
    stc
    ret
.no:
    pop es
    popa
    clc
    ret

%include "inverse8.inc"
