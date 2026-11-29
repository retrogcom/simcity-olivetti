 ; SimCity E1.12 native EGC primitives. NASM, CPU286, same appended CS.
 ; External CS symbols: egc_rows (400 words), font8_off/font14_off (words).
 ; Standalone fixtures keep both fonts in CS; production reuses guarded CGA code.
%ifndef EGC_FONT8_SEGMENT_DELTA
%define EGC_FONT8_SEGMENT_DELTA 0
%endif
%ifndef EGC_FONT14_SEGMENT_DELTA
%define EGC_FONT14_SEGMENT_DELTA 0
%endif
 ; DS at entry is game DGROUP. No assumption that SS=DS. All scratch is stack-local.
 ; Public FAR entries retain caller-cleanup stack arguments and preserve all
 ; registers except documented size results. Helpers perform no graphics I/O.
 ; Install innermost primitives while retaining original region-clip wrappers.

%macro EGC_ENTER 1
    push bp
    mov bp,sp
    sub sp,%1
    M24_SAVE_ALL
    push ds
    push es
    cld
%endmacro
%macro EGC_EXIT 0
    pop es
    pop ds
    M24_RESTORE_ALL
    mov sp,bp
    pop bp
    cld
    retf
%endmacro

egc_set_colors:                  ; (foreground,background)
    push bp
    mov bp,sp
    push ax
    mov ax,[ss:bp+6]
    mov [0124h],al
    mov ax,[ss:bp+8]
    mov [0126h],al
    pop ax
    pop bp
    retf

egc_font8:
    push ax
    mov ax,[cs:font8_off]
    mov [011Ch],ax
%if EGC_FONT8_SEGMENT_DELTA
    pushf
    mov ax,cs
    sub ax,EGC_FONT8_SEGMENT_DELTA
    mov [011Eh],ax
    popf
%else
    mov [011Eh],cs
%endif
    mov byte [0120h],8
    pop ax
    retf

egc_font14:
    push ax
    mov ax,[cs:font14_off]
    mov [011Ch],ax
%if EGC_FONT14_SEGMENT_DELTA
    pushf
    mov ax,cs
    sub ax,EGC_FONT14_SEGMENT_DELTA
    mov [011Eh],ax
    popf
%else
    mov [011Eh],cs
%endif
    mov byte [0120h],14
    pop ax
    retf

egc_rop_or:
    mov byte [011Bh],10h
    retf
egc_rop_xor:
    mov byte [011Bh],18h
    retf
egc_rop_and:
    mov byte [011Bh],08h
    retf
egc_rop_copy:
    mov byte [011Bh],00h
    retf

 ; AX=x, DX=y, CL=colour, CH=EGA logical operation 00/08/10/18.
 ; Preserve every register and ES; ignore off-screen pixels. Logical height is EGC_LOGICAL_HEIGHT.
egc_putpixel:
    M24_SAVE_ALL
    push es
    cmp ax,640
    jae .done
    cmp dx,EGC_LOGICAL_HEIGHT
    jae .done
    mov si,ax
    shr si,1
    shr si,1
    shr si,1
    mov di,dx
    shl di,1
    add si,[cs:egc_rows+di]
    and ax,7
    mov bx,ax
    mov dl,[cs:egc_pixel_masks+bx]
    mov dh,1
    mov bx,0A000h
.plane:
    mov es,bx
    mov al,[es:si]
    mov ah,dl
    not ah
    test cl,dh
    jz .source_zero
    cmp ch,08h
    je .next
    cmp ch,18h
    je .xor
    or al,dl                     ; COPY or OR one
    jmp .write
.source_zero:
    cmp ch,10h
    je .next
    cmp ch,18h
    je .next
    and al,ah                    ; COPY or AND zero
    jmp .write
.xor:
    xor al,dl
.write:
    mov [es:si],al
.next:
    add bx,0800h
    shl dh,1
    cmp dh,10h
    jb .plane
.done:
    pop es
    M24_RESTORE_ALL
    ret

 ; AX=x, DX=y -> AL=colour, zero outside logical screen. Other registers retained.
egc_getpixel:
    push bx
    push cx
    push dx
    push si
    push di
    push es
    xor cx,cx
    cmp ax,640
    jae .done
    cmp dx,EGC_LOGICAL_HEIGHT
    jae .done
    mov si,ax
    shr si,1
    shr si,1
    shr si,1
    mov di,dx
    shl di,1
    add si,[cs:egc_rows+di]
    and ax,7
    mov bx,ax
    mov dl,[cs:egc_pixel_masks+bx]
    mov dh,1
    mov bx,0A000h
.plane:
    mov es,bx
    test [es:si],dl
    jz .next
    or cl,dh
.next:
    add bx,0800h
    shl dh,1
    cmp dh,10h
    jb .plane
.done:
    mov al,cl
    xor ah,ah
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    ret

 ; Optimized solid, patterned and inverted spans, plus axis-aligned lines.
%include "rects.inc"

 ; Plane-oriented readback, with a compact cursor background-save loop.
%include "readback.inc"

 ; Planar byte/word image uploads, including shifted text and cursor masks.
%include "images.inc"

egc_reverse_planes: dw 0B800h,0B000h,0A800h,0A000h

 ; Size callbacks are hardware independent. AX/DX match original outputs.
egc_colour_size:
    push bp
    mov bp,sp
    call egc_size_core
    xor dx,dx                     ; original colour-size wrapper clears MUL high word
    shl ax,1
    rcl dx,1
    shl ax,1
    rcl dx,1
    add ax,4                      ; original does not ADC DX here
    pop bp
    retf
egc_mono_size:
    push bp
    mov bp,sp
    call egc_size_core
    add ax,4
    pop bp
    retf
egc_size_core:
    mov ax,[ss:bp+10]
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[ss:bp+6]
    shr bx,1
    shr bx,1
    shr bx,1
    sub ax,bx
    inc ax
    mov bx,[ss:bp+12]
    sub bx,[ss:bp+8]
    inc bx
    mul bx
    ret

 ; Screen copy (sourcex1,y1,x2,y2,destx,desty), inclusive byte-rounded X.
 ; Original copies whole bytes. Logical direction makes overlap bank-safe.
egc_copy:
    EGC_ENTER 22
    call cursor_flush
     ; Whole visible rectangles have byte-rounded original semantics; copy
     ; plane rows directly. Fringes retain the independent pixel fallback.
    mov ax,[ss:bp+6]
    cmp ax,[ss:bp+10]
    ja .fallback
    cmp word [ss:bp+10],640
    jae .fallback
    mov ax,[ss:bp+8]
    cmp ax,[ss:bp+12]
    ja .fallback
    cmp word [ss:bp+12],EGC_LOGICAL_HEIGHT
    jae .fallback
    mov ax,[ss:bp+14]
    cmp ax,640
    jae .fallback
    shr ax,1
    shr ax,1
    shr ax,1
    mov dx,[ss:bp+10]
    shr dx,1
    shr dx,1
    shr dx,1
    mov bx,[ss:bp+6]
    shr bx,1
    shr bx,1
    shr bx,1
    sub dx,bx
    inc dx
    add ax,dx
    cmp ax,80
    ja .fallback
    mov ax,[ss:bp+16]
    cmp ax,EGC_LOGICAL_HEIGHT
    jae .fallback
    add ax,[ss:bp+12]
    sub ax,[ss:bp+8]
    cmp ax,EGC_LOGICAL_HEIGHT
    jae .fallback
    jmp egc_copy_fast
.fallback:
    mov ax,[ss:bp+6]
    and ax,0FFF8h
    mov [ss:bp-2],ax           ; sourcex
    mov bx,[ss:bp+10]
    or bx,7
    sub bx,ax
    inc bx
    mov [ss:bp-4],bx           ; widthpixels
    cmp bx,0
    jle .done
    mov ax,[ss:bp+12]
    sub ax,[ss:bp+8]
    inc ax
    mov [ss:bp-6],ax           ; height
    cmp ax,0
    jle .done
    mov word [ss:bp-8],0       ; relativey
    mov word [ss:bp-10],1      ; ystep
    mov ax,[ss:bp+16]
    cmp ax,[ss:bp+8]
    jle .ydir
    mov ax,[ss:bp-6]
    dec ax
    mov [ss:bp-8],ax
    mov word [ss:bp-10],-1
.ydir:
    mov ax,[ss:bp+14]
    and ax,0FFF8h
    mov [ss:bp-12],ax          ; destx
    mov word [ss:bp-14],1
    mov word [ss:bp-16],0      ; initialrelativex
    cmp ax,[ss:bp-2]
    jle .row
    mov ax,[ss:bp-4]
    dec ax
    mov [ss:bp-16],ax
    mov word [ss:bp-14],-1
.row:
    mov ax,[ss:bp-16]
    mov [ss:bp-18],ax
    mov ax,[ss:bp-4]
    mov [ss:bp-20],ax
.pixel:
    mov ax,[ss:bp-2]
    add ax,[ss:bp-18]
    mov dx,[ss:bp+8]
    add dx,[ss:bp-8]
    call egc_getpixel
    mov cl,al
    xor ch,ch
    mov ax,[ss:bp-12]
    add ax,[ss:bp-18]
    mov dx,[ss:bp+16]
    add dx,[ss:bp-8]
    call egc_putpixel
    mov ax,[ss:bp-14]
    add [ss:bp-18],ax
    dec word [ss:bp-20]
    jnz .pixel
    mov ax,[ss:bp-10]
    add [ss:bp-8],ax
    dec word [ss:bp-6]
    jnz .row
.done:
    EGC_EXIT

  ; Word-copy valid rectangle, one plane at a time, logical overlap direction.
egc_copy_fast:
    mov ax,[ss:bp+6]
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-2],ax          ; source byte-column
    mov bx,[ss:bp+10]
    shr bx,1
    shr bx,1
    shr bx,1
    sub bx,ax
    inc bx
    mov [ss:bp-4],bx          ; byte width
    mov ax,[ss:bp+14]
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-14],ax         ; destination byte-column
    mov word [ss:bp-22],0
    cmp ax,[ss:bp-2]
    jbe .direction
    mov word [ss:bp-22],1     ; backwards within each row
.direction:
    mov word [ss:bp-16],0A000h
.plane:
    mov ds,[ss:bp-16]
    mov es,[ss:bp-16]
    mov ax,[ss:bp+12]
    sub ax,[ss:bp+8]
    inc ax
    mov [ss:bp-6],ax          ; rows remaining
    mov bx,[ss:bp+8]
    mov dx,[ss:bp+16]
    mov word [ss:bp-12],1
    cmp dx,bx
    jbe .topdown
    dec ax
    add bx,ax
    add dx,ax
    mov word [ss:bp-12],-1
.topdown:
    mov [ss:bp-8],bx
    mov [ss:bp-10],dx
.row:
    mov bx,[ss:bp-8]
    shl bx,1
    mov si,[cs:egc_rows+bx]
    add si,[ss:bp-2]
    mov bx,[ss:bp-10]
    shl bx,1
    mov di,[cs:egc_rows+bx]
    add di,[ss:bp-14]
    mov cx,[ss:bp-4]
    cmp word [ss:bp-22],0
    jne .backward
    cld
    test di,1
    jz .forward_words
    movsb
    dec cx
.forward_words:
    shr cx,1
    rep movsw
    adc cx,cx
    rep movsb
    jmp .nextrow
.backward:
    add si,cx
    add di,cx
    dec si
    dec di
    std
    test di,1
    jnz .backward_words
    movsb
    dec cx
.backward_words:
    dec si
    dec di
    shr cx,1
    rep movsw
    adc cx,cx
    inc si
    inc di
    rep movsb
    cld
.nextrow:
    mov ax,[ss:bp-12]
    add [ss:bp-8],ax
    add [ss:bp-10],ax
    dec word [ss:bp-6]
    jnz .row
    add word [ss:bp-16],0800h
    cmp word [ss:bp-16],0B800h
    jbe .plane
    EGC_EXIT

egc_pixel_masks: db 80h,40h,20h,10h,8,4,2,1
