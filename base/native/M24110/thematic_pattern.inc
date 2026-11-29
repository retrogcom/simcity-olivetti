 ; Bounded opaque6x6 thematic rectangle. Existing84-byte EGC_ENTER frame.
 ; Only COPY, ordered whole-visible6x6 qualifies. Original clipping wrappers
 ; remain outside this innermost primitive; other contracts use08 small path.
 ; Source pattern phase is absolute screen coordinate, not rectangle-relative.
 ; Four phase bytes are read once. Rows0/4 and1/5 share a bank and pattern;
 ; emit those pairs together, reusing address/value registers. No extra state.
%define TP_ROWS -12
%define TP_VALUES -20
%define TP_INVERSE -28
%define TP_MASK -30
%define TP_KEEP -32
%define TP_FG -34
%define TP_BG -36
%define TP_BIT -38
%define TP_SEG -40

egc_thematic6_try:
    cmp byte [011Bh],0
    jne egc_pattern_small_try
    mov ax,[ss:bp+10]
    sub ax,[ss:bp+6]
    cmp ax,5
    jne egc_pattern_small_try
    mov ax,[ss:bp+12]
    sub ax,[ss:bp+8]
    cmp ax,5
    jne egc_pattern_small_try
    cmp word [ss:bp+6],634
    ja egc_pattern_small_try
    cmp word [ss:bp+8],EGC_LOGICAL_HEIGHT-6
    ja egc_pattern_small_try
     ; Preserve08 streaming behavior if the DS pattern table could alias VRAM.
    mov ax,ds
    cmp ax,09F00h
    jb .source_ram
    cmp ax,0C000h
    jb egc_pattern_small_try
.source_ram:
    mov cx,[ss:bp+6]
    and cx,7
    mov ax,0FC00h
    shr ax,cl
    xchg al,ah
    mov [ss:bp+TP_MASK],ax
    not ax
    mov [ss:bp+TP_KEEP],ax
    mov dx,[ss:bp+6]
    shr dx,1
    shr dx,1
    shr dx,1
    mov bx,[ss:bp+8]
    shl bx,1
%assign TP_ROW 0
%rep 4
    mov di,[cs:egc_rows+bx+TP_ROW*2]
    add di,dx
    mov [ss:bp+TP_ROWS+TP_ROW*2],di
%assign TP_ROW TP_ROW+1
%endrep
    mov ax,[0126h]
    mov [ss:bp+TP_BG],ax
    xor ax,[0124h]
    and ax,15
    mov [ss:bp+TP_FG],ax
    jz .patterns_ready
    mov si,[ss:bp+14]
    and si,15
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    add si,0512h
    mov bx,[ss:bp+8]
    and bx,3
    shl bx,1
%assign TP_PHASE 0
%rep 4
    mov al,[bx+si]
    mov ah,al
    and ax,[ss:bp+TP_MASK]
    mov [ss:bp+TP_VALUES+TP_PHASE*2],ax
    xor ax,[ss:bp+TP_MASK]
    mov [ss:bp+TP_INVERSE+TP_PHASE*2],ax
%if TP_PHASE<3
    add bx,2
    and bx,6
%endif
%assign TP_PHASE TP_PHASE+1
%endrep
.patterns_ready:
    mov word [ss:bp+TP_SEG],0A000h
    mov cx,1
    mov dx,[ss:bp+TP_KEEP]
    cmp byte [ss:bp+TP_MASK+1],0
    je egc_thematic6_byte_plane
    jmp egc_thematic6_word_plane

%macro TP_SIX_PLANES 1
egc_thematic6_%1_plane:
    mov es,[ss:bp+TP_SEG]
    test [ss:bp+TP_FG],cx
    jz %%constant
    lea si,[bp+TP_VALUES]
    test [ss:bp+TP_BG],cx
    jz %%variable
    lea si,[bp+TP_INVERSE]
%%variable:
%assign TP_ROW 0
%rep 4
    mov di,[ss:bp+TP_ROWS+TP_ROW*2]
%ifidni %1,word
    mov ax,[ss:si+TP_ROW*2]
    mov bx,[es:di]
    and bx,dx
    or bx,ax
    mov [es:di],bx
%if TP_ROW < 2
    mov bx,[es:di+80]
    and bx,dx
    or bx,ax
    mov [es:di+80],bx
%endif
%else
    mov al,[ss:si+TP_ROW*2]
    mov bl,[es:di]
    and bl,dl
    or bl,al
    mov [es:di],bl
%if TP_ROW < 2
    mov bl,[es:di+80]
    and bl,dl
    or bl,al
    mov [es:di+80],bl
%endif
%endif
%assign TP_ROW TP_ROW+1
%endrep
    jmp %%next
%%constant:
    test [ss:bp+TP_BG],cx
    jnz %%set
%assign TP_ROW 0
%rep 4
    mov di,[ss:bp+TP_ROWS+TP_ROW*2]
%ifidni %1,word
    and [es:di],dx
%if TP_ROW < 2
    and [es:di+80],dx
%endif
%else
    and [es:di],dl
%if TP_ROW < 2
    and [es:di+80],dl
%endif
%endif
%assign TP_ROW TP_ROW+1
%endrep
    jmp %%next
%%set:
    mov ax,[ss:bp+TP_MASK]
%assign TP_ROW 0
%rep 4
    mov di,[ss:bp+TP_ROWS+TP_ROW*2]
%ifidni %1,word
    or [es:di],ax
%if TP_ROW < 2
    or [es:di+80],ax
%endif
%else
    or [es:di],al
%if TP_ROW < 2
    or [es:di+80],al
%endif
%endif
%assign TP_ROW TP_ROW+1
%endrep
%%next:
    add word [ss:bp+TP_SEG],0800h
    shl cx,1
    cmp cx,16
    jb egc_thematic6_%1_plane
    jmp egc_rect_done
%endmacro
    TP_SIX_PLANES word
    TP_SIX_PLANES byte
