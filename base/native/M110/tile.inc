 ; Public tile callback; retain the original clip wrapper for partial tiles.
native_tile:
    EGC_ENTER 0
    call cursor_touch_public_tile
    mov ax,[ss:bp+8]
    test ax,7
    jnz .fallback
    cmp ax,624
    ja .fallback
    mov dx,[ss:bp+10]
    cmp dx,382
    ja .fallback
    mov bx,[012Ah]
    or bx,[012Ch]
    jnz .fallback
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .fallback
    mov si,[ss:bp+6]
    cmp si,959
    ja .fallback
    cmp byte [cs:animation_phase],2
    jne .ordinary
    push bp
    push si
    push ds
    call animation_try_tile
    pop ds
    pop si
    pop bp
    jc .composed
.ordinary:
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    add si,[00FCh]
    mov ds,[00FEh]
    call tile_upload
.composed:
    EGC_EXIT
.fallback:
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
    jmp far [cs:original_tile]

 ; DS:SI row-major 16x16 monochrome bitmap, AX=x byte-aligned, DX=y.
 ; No VRAM reads. Each bank gets four words, with constant destination strides.
 ; SS is the original game DGROUP, as required by the original mono primitives.
tile_upload:
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,dx
    shl bx,1
    mov di,0B800h
    mov es,di
%assign BANK 0
%rep 4
    mov di,[ss:bx+013Ch+BANK*2]
    add di,ax
%assign GROUP 0
%rep 4
    mov cx,[si+BANK*2+GROUP*8]
    mov [es:di+GROUP*80],cx
%assign GROUP GROUP+1
%endrep
%assign BANK BANK+1
%endrep
    ret
