 ; (x1,y1,x2,y2,farbuffer), original CD0A layout. The buffer begins
 ; widthbits,height words, followed by each row's planes3,2,1,0.
 ; Out-of-screen samples are zero; this preserves clipped cursor save-under.
egc_readback:
    EGC_ENTER 14
    call cursor_touch_rect
    mov ax,[ss:bp+6]
    sar ax,1
    sar ax,1
    sar ax,1
    mov [ss:bp-2],ax
    mov bx,[ss:bp+10]
    sar bx,1
    sar bx,1
    sar bx,1
    sub bx,ax
    inc bx
    jle .done
    mov [ss:bp-4],bx
    mov ax,[ss:bp+12]
    sub ax,[ss:bp+8]
    inc ax
    jle .done
    mov [ss:bp-6],ax
    les di,[ss:bp+14]
    mov ax,bx
    shl ax,1
    shl ax,1
    shl ax,1
    stosw
    mov ax,[ss:bp-6]
    stosw
    mov [ss:bp-8],di
    mov ax,[ss:bp+16]
    mov [ss:bp-10],ax
    mov ax,[ss:bp+8]
    mov [ss:bp-12],ax
     ; Fast path only for wholly visible samples and a nonwrapping output.
     ; Preserve the exact existing zero-filled/clipped path below otherwise.
    cmp word [ss:bp-2],0
    jl .row
    mov ax,[ss:bp-2]
    add ax,[ss:bp-4]
    cmp ax,80
    ja .row
    cmp word [ss:bp+8],0
    jl .row
    cmp word [ss:bp+12],EGC_LOGICAL_HEIGHT
    jae .row
    cmp word [ss:bp+14],0FFFBh
    ja .row
    mov ax,[ss:bp-4]
    mul word [ss:bp-6]
    or dx,dx
    jnz .row
    shl ax,1
    jc .row
    shl ax,1
    jc .row
    add ax,[ss:bp-8]
    jc .row
    jmp egc_readback_planes
.row:
    mov word [ss:bp-14],0B800h
.plane:
    mov ds,[ss:bp-14]
    mov es,[ss:bp-10]
    mov di,[ss:bp-8]
    mov cx,[ss:bp-4]
    mov bx,[ss:bp-2]
    mov si,[ss:bp-12]
    cmp si,EGC_LOGICAL_HEIGHT
    jae .zero_row
    shl si,1
    mov si,[cs:egc_rows+si]
    add si,bx
    cmp bx,0
    jl .edge
    mov ax,bx
    add ax,cx
    cmp ax,80
    ja .edge
    test di,1
    jnz .bytes
    test si,1
    jnz .bytes
    shr cx,1
    rep movsw
    adc cx,cx
.bytes:
    rep movsb
    jmp .after_plane
.edge:
    xor ax,ax
    cmp bx,80
    jae .store
    mov al,[si]
.store:
    stosb
    inc si
    inc bx
    loop .edge
    jmp .after_plane
.zero_row:
    xor ax,ax
    rep stosb
.after_plane:
    mov [ss:bp-8],di
    sub word [ss:bp-14],0800h
    cmp word [ss:bp-14],0A000h
    jae .plane
    inc word [ss:bp-12]
    dec word [ss:bp-6]
    jnz .row
.done:
    EGC_EXIT

 ; Each plane is selected once. Output rows retain original I/R/G/B order:
 ; after copying one plane's width bytes, skip the other three plane spans.
 ; SI/DI may be odd: 286 MOVSW supports this, with no aperture boundary risk.
 ; The 24-pixel cursor path uses one word and one byte per row.
egc_readback_planes:
    mov dx,[ss:bp-4]
    mov ax,dx
    shl dx,1
    add dx,ax
    mov word [ss:bp-14],0B800h
    mov es,[ss:bp-10]
.plane:
    mov ds,[ss:bp-14]
    mov di,[ss:bp-8]
    mov bx,[ss:bp+8]
    shl bx,1
    mov ax,[ss:bp-6]
    cmp word [ss:bp-4],3
    je .cursor_select
     ; Width and tail parity are invariant across a plane. The old current-Y
     ; local is dead on this bounded path; reuse it for the word count.
    mov cx,[ss:bp-4]
    shr cx,1
    mov [ss:bp-12],cx
    test byte [ss:bp-4],1
    jnz .odd_row
%macro EGC_READBACK_BODY 2
    mov si,[cs:egc_rows+bx+%2]
    add si,[ss:bp-2]
    mov cx,[ss:bp-12]
    rep movsw
%if %1
    movsb
%endif
    add di,dx
%endmacro
%macro EGC_READBACK_ROWS 2
%1:
    cmp ax,4
    jb %%tail
%%four:
    EGC_READBACK_BODY %2,0
    EGC_READBACK_BODY %2,2
    EGC_READBACK_BODY %2,4
    EGC_READBACK_BODY %2,6
    add bx,8
    sub ax,4
    cmp ax,4
    jae %%four
    or ax,ax
    jz .next_plane
%%tail:
%%row:
    EGC_READBACK_BODY %2,0
    add bx,2
    dec ax
    jnz %%row
    jmp .next_plane
%endmacro
    EGC_READBACK_ROWS .even_row,0
    EGC_READBACK_ROWS .odd_row,1
 ; Common cursor save: preserve plane/row access order, but remove16 row
 ; loop updates for the bounded24x16 case. Other heights keep the old loop.
.cursor_select:
    cmp ax,16
    jne .cursor_row
%assign RB_ROW 0
%rep 16
    mov si,[cs:egc_rows+bx+RB_ROW*2]
    add si,[ss:bp-2]
    movsw
    movsb
    add di,dx
%assign RB_ROW RB_ROW+1
%endrep
    jmp .next_plane
.cursor_row:
    mov si,[cs:egc_rows+bx]
    add si,[ss:bp-2]
    movsw
    movsb
    add di,dx
    add bx,2
    dec ax
    jnz .cursor_row
.next_plane:
    mov ax,[ss:bp-4]
    add [ss:bp-8],ax
    sub word [ss:bp-14],0800h
    cmp word [ss:bp-14],0A000h
    jae .plane
    EGC_EXIT
