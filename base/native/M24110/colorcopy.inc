 ; General colour COPY with guarded edges and an unmasked interior, CPU286.
 ; Entry per-plane after complete source/clip validation. At least3 output bytes.
 ; Every interior shifted window spans two valid bytes: a full8-pixel interior
 ; cannot include source prefix/suffix padding. First/last retain guarded reads.
 ; Existing54-byte image frame. No added stack, tables or cached pixels.

%macro EGC_COLOUR_EDGE_STORE 1
    cmp byte [ss:bp+%1],0FFh
    je %%store
    mov ah,[es:di]
    xor al,ah
    and al,[ss:bp+%1]
    xor al,ah
%%store:
    stosb
%endmacro

%macro EGC_COLOUR_COPY_ROWS 1
%%row:
    mov bx,[ss:bp-30]
    shl bx,1
    mov di,[cs:egc_rows+bx]
    add di,[ss:bp-32]
    mov si,[ss:bp-50]
    mov bx,[ss:bp-36]
%if %1
    mov cl,[ss:bp-38]
%endif
    EGC_PLANAR_SOURCE %1,0
    EGC_COLOUR_EDGE_STORE -40
%if %1
    mov dx,[ss:bp-34]
    sub dx,2
     ; Little-endian word ROL places the shifted window directly in AL.
     ; Keep identical two-byte reads and byte stores, including streaming
     ; source/destination aliases, without XCHG plus MOV per interior byte.
%%interior:
    mov ax,[si+bx]
    rol ax,cl
    inc bx
    stosb
    dec dx
    jnz %%interior
    EGC_PLANAR_SOURCE 1,0
%else
    add si,bx
    mov cx,[ss:bp-34]
    sub cx,2
    test di,1
    jz %%words
    movsb
    dec cx
%%words:
    shr cx,1
    rep movsw
    adc cx,cx
    rep movsb
    lodsb
%endif
    EGC_COLOUR_EDGE_STORE -42
    mov ax,[ss:bp-6]
    add [ss:bp-50],ax
    inc word [ss:bp-30]
    dec word [ss:bp-28]
    jnz %%row
    jmp egc_image_plane_next
%endmacro

egc_colour_copy_aligned:
    EGC_COLOUR_COPY_ROWS 0
egc_colour_copy_shifted:
    EGC_COLOUR_COPY_ROWS 1
