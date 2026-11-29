 ; Fully validated, wholly visible byte-aligned colour COPY.
 ; Entered from egc_image_common with its existing54-byte frame and locals:
 ; -4 bytes/plane row; -8 source base; +6 x;+8 y;+12 source segment;+16 height.
 ; Preserve original row-interleaved I/R/G/B source and caller's return contract.
 ; No extra frame space, cache, I/O, or source/destination speculative reads.
egc_image_fast:
    mov bx,[ss:bp+6]
    shr bx,1
    shr bx,1
    shr bx,1
    mov [ss:bp-24],bx           ; constant destination byte column
    mov cx,[ss:bp-4]
    mov dx,cx
    shl dx,1
    add dx,cx                  ; skip other three source planes per row
    mov ax,.words
    test bx,1
    jnz .odd_destination
    test cx,1
    jz .selected
    mov ax,.words_tail
    jmp .selected
.odd_destination:
    dec cx
    mov ax,.prefix_words
    test cx,1
    jz .selected
    mov ax,.prefix_words_tail
.selected:
    shr cx,1
    mov [ss:bp-30],cx
    cmp word [ss:bp-4],3
    jne .set_loop
    cmp word [ss:bp+16],16
    jne .cursor_general
    mov ax,.cursor_16_even
    test bx,1
    jz .set_loop
    mov ax,.cursor_16_odd
    jmp .set_loop
.cursor_general:
    mov ax,.cursor_even
    test bx,1
    jz .set_loop
    mov ax,.cursor_odd
.set_loop:
    mov [ss:bp-36],ax
    mov ds,[ss:bp+12]
    mov word [ss:bp-26],0B800h
.plane:
    mov es,[ss:bp-26]
    mov si,[ss:bp-8]
    mov bx,[ss:bp+8]
    shl bx,1
    mov ax,[ss:bp+16]
    jmp word [ss:bp-36]

%macro EGC_ALIGNED_BODY 4
    mov di,[cs:egc_rows+bx+%4]
    add di,[ss:bp-24]
%if %1
    movsb
%endif
%if %2
    movsw
%else
    mov cx,[ss:bp-30]
    rep movsw
%endif
%if %3
    movsb
%endif
    add si,dx
%endmacro

 ; Four consecutive rows retain the original source/read/write order. Only
 ; loop bookkeeping is batched; short images and final1..3 rows remain exact.
%macro EGC_ALIGNED_ROW 4
%1:
%if %3 == 0
    cmp ax,4
    jb %%tail
%%four:
    EGC_ALIGNED_BODY %2,%3,%4,0
    EGC_ALIGNED_BODY %2,%3,%4,2
    EGC_ALIGNED_BODY %2,%3,%4,4
    EGC_ALIGNED_BODY %2,%3,%4,6
    add bx,8
    sub ax,4
    cmp ax,4
    jae %%four
    or ax,ax
    jz .next_plane
%%tail:
%endif
%%row:
    EGC_ALIGNED_BODY %2,%3,%4,0
    add bx,2
    dec ax
    jnz %%row
    jmp .next_plane
%endmacro

    EGC_ALIGNED_ROW .words,0,0,0
    EGC_ALIGNED_ROW .words_tail,0,0,1
    EGC_ALIGNED_ROW .prefix_words,1,0,0
    EGC_ALIGNED_ROW .prefix_words_tail,1,0,1
    EGC_ALIGNED_ROW .cursor_even,0,1,1
    EGC_ALIGNED_ROW .cursor_odd,1,1,0

 ; Common24x16 cursor restore, using the same source and destination sequence
 ; as the general cursor loop. Admission above already checked the full image.
%macro EGC_CURSOR_COPY16 2
%1:
%assign AC_ROW 0
%rep 16
    mov di,[cs:egc_rows+bx+AC_ROW*2]
    add di,[ss:bp-24]
%if %2
    movsb
    movsw
%else
    movsw
    movsb
%endif
    add si,dx
%assign AC_ROW AC_ROW+1
%endrep
    jmp .next_plane
%endmacro
    EGC_CURSOR_COPY16 .cursor_16_even,0
    EGC_CURSOR_COPY16 .cursor_16_odd,1

.next_plane:
    mov ax,[ss:bp-4]
    add [ss:bp-8],ax
    sub word [ss:bp-26],0800h
    cmp word [ss:bp-26],0A000h
    jae .plane
    EGC_EXIT

