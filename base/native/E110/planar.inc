 ; General shifted/clipped planar image loops. Existing54-byte frame.
 ; Geometry/source bounds are established by egc_image_general.
 ; Plane-outer traversal hoists ES, coefficients and ROP decisions.
 ; Stack -44/-46 retain firstY/height; -48 is last source byte index.
 ; After clipping, -20 holds the row handler selected once for the whole call.
 ; All source windows stay within each declared plane row; no speculative reads.

%macro EGC_PLANAR_SOURCE 1-2 1
%if %1 = 0
    mov al,[si+bx]
    inc bx
%else
    cmp bx,[ss:bp-48]
    jae %%edge
    mov ax,[si+bx]
    xchg al,ah
    inc bx
    jmp %%shift
%%edge:
    xor ax,ax
    cmp bx,0FFFFh
    je %%prefix
    mov ah,[si+bx]
    inc bx
    jmp %%shift
%%prefix:
    mov al,[si]
    inc bx
%%shift:
    shl ax,cl
    mov al,ah
%endif
%if %2
    and al,[ss:bp-53]
    xor al,[ss:bp-54]
%endif
%endmacro

%macro EGC_PLANAR_ROWS 2
%%row:
    mov bx,[ss:bp-30]
    shl bx,1
    mov di,[cs:egc_rows+bx]
    add di,[ss:bp-32]
    mov si,[ss:bp-50]
    mov bx,[ss:bp-36]
    mov cl,[ss:bp-38]
    mov dl,[ss:bp-34]
    mov dh,[ss:bp-40]
%%byte:
    cmp dl,1
    jne %%mask
    and dh,[ss:bp-42]
%%mask:
    EGC_PLANAR_SOURCE %2
%ifidni %1,copy
    cmp dh,0FFh
    je %%store
    mov ah,[es:di]
    xor al,ah
    and al,dh
    xor al,ah
%%store:
    stosb
%elifidni %1,and
    not dh
    or al,dh
    not dh
    and [es:di],al
    inc di
%elifidni %1,or
    and al,dh
    or [es:di],al
    inc di
%else
    and al,dh
    xor [es:di],al
    inc di
%endif
    dec dl
    jz %%next_row
    mov dh,0FFh
    jmp %%byte
%%next_row:
    mov ax,[ss:bp-6]
    add [ss:bp-50],ax
    inc word [ss:bp-30]
    dec word [ss:bp-28]
    jnz %%row
    jmp egc_image_plane_next
%endmacro

egc_image_planes:
    mov ax,[ss:bp-30]
    mov [ss:bp-44],ax
    mov ax,[ss:bp-28]
    mov [ss:bp-46],ax
    mov ax,[ss:bp-4]
    dec ax
    mov [ss:bp-48],ax
    mov ds,[ss:bp+12]
    mov word [ss:bp-26],0
    mov word [ss:bp-52],8
    cmp byte [ss:bp-14],08h
    je .and
    cmp byte [ss:bp-14],10h
    je .or
    cmp byte [ss:bp-14],18h
    je .xor
     ; COPY colour spans have no mono coefficients. For three or more output
     ; bytes, separate the guarded edges from the fully covered interior.
    cmp word [ss:bp-2],4
    jne .ordinary_copy
    cmp word [ss:bp-34],3
    jb .ordinary_copy
    cmp word [ss:bp-38],0
    je .colour_aligned
    mov ax,egc_colour_copy_shifted
    jmp .selected
.colour_aligned:
    mov ax,egc_colour_copy_aligned
    jmp .selected
.ordinary_copy:
    cmp word [ss:bp-38],0
    je .copy_aligned
    mov ax,egc_image_copy_shifted
    jmp .selected
.copy_aligned:
    mov ax,egc_image_copy_aligned
    jmp .selected
.and:
    cmp word [ss:bp-38],0
    je .and_aligned
    mov ax,egc_image_and_shifted
    jmp .selected
.and_aligned:
    mov ax,egc_image_and_aligned
    jmp .selected
.or:
    cmp word [ss:bp-38],0
    je .or_aligned
    mov ax,egc_image_or_shifted
    jmp .selected
.or_aligned:
    mov ax,egc_image_or_aligned
    jmp .selected
.xor:
    cmp word [ss:bp-38],0
    je .xor_aligned
    mov ax,egc_image_xor_shifted
    jmp .selected
.xor_aligned:
    mov ax,egc_image_xor_aligned
    jmp .selected
.selected:
     ; Source skipping is complete; relative-Y local-20 is now free.
    mov [ss:bp-20],ax
.plane:
    mov bx,[ss:bp-26]
    mov es,[cs:egc_reverse_planes+bx]
    mov word [ss:bp-54],0FF00h
    cmp word [ss:bp-2],1
    jne .coefficients
    xor bx,bx
    mov dl,[ss:bp-52]
    mov al,[ss:bp-16]
    xor al,[ss:bp-18]
    test al,dl
    jz .mono_constant
    mov bh,0FFh
.mono_constant:
    test [ss:bp-18],dl
    jz .mono_coefficients
    mov bl,0FFh
.mono_coefficients:
    mov [ss:bp-54],bx
.coefficients:
    mov ax,[ss:bp-8]
    mov [ss:bp-50],ax
    mov ax,[ss:bp-44]
    mov [ss:bp-30],ax
    mov ax,[ss:bp-46]
    mov [ss:bp-28],ax
    jmp word [ss:bp-20]
egc_image_plane_next:
    cmp word [ss:bp-2],1
    je .mono
    mov ax,[ss:bp-4]
    add [ss:bp-8],ax
.mono:
    add word [ss:bp-26],2
    shr word [ss:bp-52],1
    jnz egc_image_planes.plane
    EGC_EXIT

egc_image_copy_aligned:
    EGC_PLANAR_ROWS copy,0
egc_image_copy_shifted:
    EGC_PLANAR_ROWS copy,1
egc_image_and_aligned:
    EGC_PLANAR_ROWS and,0
egc_image_and_shifted:
    EGC_PLANAR_ROWS and,1
egc_image_or_aligned:
    EGC_PLANAR_ROWS or,0
egc_image_or_shifted:
    EGC_PLANAR_ROWS or,1
egc_image_xor_aligned:
    EGC_PLANAR_ROWS xor,0
egc_image_xor_shifted:
    EGC_PLANAR_ROWS xor,1

%include "colorcopy.inc"
