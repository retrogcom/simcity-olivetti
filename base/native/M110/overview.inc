 ; One pass through the original column-major City Form world/cache arrays.
 ; Whole-map coverage is certified once; no cache, heap, or strip buffer added.
 ; Original CD42 remains the path for unsupported IDs and partial visibility.
%define MO_BASE -2
%define MO_SEG -4
%define MO_X -6
%define MO_Y0 -8
%define MO_BYTE -10
%define MO_SHIFT -12
%define MO_KEEP -14
%define MO_COLS -16
%define MO_PAINT -18
native_overview_draw:
    EGC_ENTER 18
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .fallback
    mov dx,ss
    cmp ax,dx
    jne .fallback
    cmp [05990h],ax
    jne .fallback
    cmp word [2B4Ah],3
    jne .fallback
    cmp word [2B4Ch],3
    jne .fallback
    cmp word [2B4Eh],3
    jne .fallback
    cmp word [0CD42h],native_mask
    jne .fallback
    mov ax,cs
    cmp [0CD44h],ax
    jne .fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    or ax,[0128h]
    jnz .fallback
    mov es,[cs:graphics_seg]
    cmp word [es:01D6Eh],0C022h
    jne .fallback
    mov ax,[cs:clip_seg]
    cmp [0598Eh],ax
    jne .fallback
    mov es,ax
    mov ax,[es:0EF40h]
    cmp ax,0F4C0h
    ja .fallback
    mov [ss:bp+MO_BASE],ax
    mov ax,[es:0EF42h]
    cmp ax,9000h
    jae .fallback
    mov [ss:bp+MO_SEG],ax
    mov ax,[2AE0h]
    cmp ax,280
    ja .fallback
    mov [ss:bp+MO_X],ax
    mov bx,ax
    add bx,359
    mov dx,[2ADEh]
    cmp dx,98
    ja .fallback
    mov [ss:bp+MO_Y0],dx
    mov cx,dx
    add cx,299
    call mono_clip_covers
    jnc .fallback
    mov si,611Ch
    mov di,8E0Ah
    mov word [ss:bp+MO_COLS],120
.column:
    mov ax,[ss:bp+MO_X]
    mov cx,ax
    and cx,7
    mov [ss:bp+MO_SHIFT],cx
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp+MO_BYTE],ax
    mov ax,00E0h
    ror ax,cl
    not ax
    mov [ss:bp+MO_KEEP],ax
    mov ax,.byte
    cmp cx,5
    jbe .selected
    mov ax,.word
.selected:
     ; Only columns crossing a deferred cursor need the conditional paint path.
     ; Clean cells never erase it, and other columns keep the direct kernel.
    cmp byte [cs:cursor_pending],0
    je .dispatch
    mov bx,[ss:bp+MO_X]
    cmp bx,[cs:cursor_right]
    jg .dispatch
    add bx,2
    cmp bx,[cs:cursor_left]
    jl .dispatch
    mov ax,.cursor_byte
    cmp cx,5
    jbe .dispatch
    mov ax,.cursor_word
.dispatch:
    mov [ss:bp+MO_PAINT],ax
    mov es,[cs:clip_seg]
    mov dx,[ss:bp+MO_Y0]
    mov cx,100
.cell:
    lodsw
    and ax,03FFh
    cmp [es:di],ax
    je .next
    mov [es:di],ax
    push si
    push di
    push cx
    push dx
    mov bx,ax
    shl ax,1
    add ax,bx
    add ax,[ss:bp+MO_BASE]
    cmp bx,960
    jae .original_cell
    push ds
    mov si,ax
    mov ds,[ss:bp+MO_SEG]
    mov di,dx
    shl di,1
    mov di,[ss:di+013Ch]
    add di,[ss:bp+MO_BYTE]
    mov ax,0B800h
    mov es,ax
    mov cx,[ss:bp+MO_SHIFT]
    mov bx,[ss:bp+MO_KEEP]
    call word [ss:bp+MO_PAINT]
    pop ds
    jmp .painted
.original_cell:
    PUSHI 3
    PUSHI 3
    push word [ss:bp+MO_SEG]
    push ax
    push dx
    push word [ss:bp+MO_X]
    call far [0CD42h]
    add sp,12
.painted:
    pop dx
    pop cx
    pop di
    pop si
    mov es,[cs:clip_seg]
.next:
    add di,2
    add dx,3
    dec cx
    jnz .cell
    add word [ss:bp+MO_X],3
    dec word [ss:bp+MO_COLS]
    jnz .column
    stc
    EGC_EXIT
%macro MO_NEXT 0
    add di,2000h
    jns %%bank
    add di,8050h
%%bank:
%endmacro
.cursor_byte:
    call .touch
    jmp .byte
.cursor_word:
    call .touch
    jmp .word
.touch:
    cmp byte [cs:cursor_pending],0
    je .untouched
    cmp dx,[cs:cursor_bottom]
    jg .untouched
    mov ax,dx
    add ax,2
    cmp ax,[cs:cursor_top]
    jl .untouched
    call cursor_flush
.untouched:
    ret
.byte:
%rep 3
    lodsb
    and al,0E0h
    shr al,cl
    mov ah,[es:di]
    and ah,bl
    or al,ah
    mov [es:di],al
    MO_NEXT
%endrep
    ret
.word:
%rep 3
    lodsb
    and al,0E0h
    xor ah,ah
    ror ax,cl
    mov dx,[es:di]
    and dx,bx
    or ax,dx
    mov [es:di],ax
    MO_NEXT
%endrep
    ret
.fallback:
    mov bx,[ss:bp]
    mov word [ss:bx-12h],8E08h
    mov ax,[cs:clip_seg]
    mov [ss:bx-10h],ax
    clc
    EGC_EXIT
