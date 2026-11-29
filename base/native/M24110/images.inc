 ; Byte-oriented SimCity colour/mono image primitives, CPU286.
 ; Included in primitives.inc between egc_readback and egc_reverse_planes.
 ; FAR (x,y,sourceOffset,sourceSegment,widthPixels,height), caller cleanup.
 ; DS012A/012C are nonnegative source trims; DS011B ROP, DS0124/0126 fg/bg.
 ; Preserve GPR/DS/ES, clear DF, preserve IF. No per-pixel calls or I/O.
 ; The declared source payload must fit its segment; invalid ranges are ignored.
 ; Existing aligned COPY/mono paths stay intact after bounded input validation.

egc_image_upload:
    call cursor_touch_image
    jmp egc_tiny3_entry
egc_image_upload_generic:
    EGC_ENTER 54
    mov word [ss:bp-2],4
    jmp egc_image_common
egc_mono_image:
    call cursor_touch_image
    EGC_ENTER 54
    jmp egc_glyph_select
egc_image_common:
    mov ax,[ss:bp+14]
    cmp ax,0
    jle .done
    cmp ax,4096
    ja .done
    cmp word [ss:bp+16],0
    jle .done
    add ax,7
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-4],ax            ; source bytes per plane row
    mul word [ss:bp-2]
    mov [ss:bp-6],ax            ; source stride
     ; Validate the full declared source range without 16-bit wrap. A payload
     ; ending exactly at segment offset10000h is valid; it is never reread.
    mul word [ss:bp+16]
    add ax,[ss:bp+10]
    adc dx,0
    or dx,dx
    jz .source_ok
    cmp dx,1
    jne .done
    or ax,ax
    jnz .done
.source_ok:
    mov ax,[ss:bp+10]
    mov [ss:bp-8],ax            ; row source offset
    mov ax,[012Ah]
    cmp ax,[ss:bp+14]
    jae .done
    mov [ss:bp-10],ax           ; first source x
    mov ax,[ss:bp+14]
    sub ax,[012Ch]
    jc .done
    cmp ax,[ss:bp-10]
    jbe .done
    mov [ss:bp-12],ax           ; exclusive source x end
    mov al,[011Bh]
    mov [ss:bp-14],al           ; ROP
    mov al,[0124h]
    mov [ss:bp-16],al           ; foreground
    mov al,[0126h]
    mov [ss:bp-18],al           ; background
    mov word [ss:bp-20],0       ; relative y
     ; Small text and cursor masks reuse one shifted source row across planes.
    cmp word [ss:bp-2],1
    jne .ordinary
    jmp egc_mono_small_select
.ordinary:
    cmp word [ss:bp-10],0
    jne egc_image_general
    mov ax,[ss:bp-12]
    cmp ax,[ss:bp+14]
    jne egc_image_general
    or ax,[ss:bp+6]
    test ax,7
    jnz egc_image_general
    cmp word [ss:bp+6],0
    jl egc_image_general
    mov ax,[ss:bp+6]
    add ax,[ss:bp+14]
    cmp ax,640
    ja egc_image_general
    cmp word [ss:bp+8],0
    jl egc_image_general
    mov ax,[ss:bp+8]
    add ax,[ss:bp+16]
    cmp ax,EGC_LOGICAL_HEIGHT
    ja egc_image_general
    cmp word [ss:bp-2],1
    je egc_mono_fast
    cmp byte [ss:bp-14],0
    jne egc_image_general
    jmp egc_image_fast
.done:
    EGC_EXIT

egc_mono_small_fallback equ egc_image_common.ordinary

 ; Clip once in source coordinates, then generate complete destination bytes.
 ; Output byte uses a guarded two-byte source window shifted0..7 bits. Only
 ; first/last destination bytes are masked, including one-byte rectangles.
egc_image_general:
    mov ax,[ss:bp+6]
    cmp ax,640
    jge .done
    cmp ax,-4095
    jl .done
    or ax,ax
    jns .left_ok
    neg ax
    cmp ax,[ss:bp-10]
    jle .left_ok
    mov [ss:bp-10],ax
.left_ok:
    mov ax,640
    sub ax,[ss:bp+6]
    cmp ax,[ss:bp-12]
    jge .right_ok
    mov [ss:bp-12],ax
.right_ok:
    mov ax,[ss:bp-10]
    cmp ax,[ss:bp-12]
    jge .done
    add ax,[ss:bp+6]           ; visible inclusive destination left
    mov bx,ax
    shr bx,1
    shr bx,1
    shr bx,1
    mov [ss:bp-32],bx          ; first destination byte column
    and ax,7
    mov cl,al
    mov al,0FFh
    shr al,cl
    mov [ss:bp-40],al          ; first-byte mask
    mov ax,[ss:bp-12]
    add ax,[ss:bp+6]           ; visible exclusive destination end
    mov cx,ax
    dec ax
    shr ax,1
    shr ax,1
    shr ax,1
    sub ax,bx
    inc ax
    mov [ss:bp-34],ax          ; visible destination byte count1..80
    and cx,7
    mov al,0FFh
    jz .last_mask
    mov dl,8
    sub dl,cl
    mov cl,dl
    shl al,cl
.last_mask:
    mov [ss:bp-42],al
    mov ax,bx
    shl ax,1
    shl ax,1
    shl ax,1
    sub ax,[ss:bp+6]           ; source pixel corresponding to destination bit7
    mov cx,ax
    and cx,7
    mov [ss:bp-38],cx          ; left shift0..7
    sar ax,1
    sar ax,1
    sar ax,1
    mov [ss:bp-36],ax          ; initial source byte index; -1 allowed as zero
    mov ax,[ss:bp+8]
    cmp ax,EGC_LOGICAL_HEIGHT
    jge .done
    cmp ax,-32768
    je .done
    or ax,ax
    jns .top_ok
    neg ax
    cmp ax,[ss:bp+16]
    jae .done
    mov [ss:bp-20],ax          ; skipped source rows
    xor ax,ax
.top_ok:
    mov [ss:bp-30],ax          ; first visible y
    mov bx,EGC_LOGICAL_HEIGHT
    sub bx,ax
    mov ax,[ss:bp+16]
    sub ax,[ss:bp-20]
    cmp ax,bx
    jbe .height_ok
    mov ax,bx
.height_ok:
    mov [ss:bp-28],ax          ; remaining visible rows
    mov ax,[ss:bp-20]
    mul word [ss:bp-6]
    add ax,[ss:bp-8]
    mov [ss:bp-8],ax
    jmp egc_image_planes
.done:
    EGC_EXIT

%include "planar.inc"

%include "tiny3.inc"
%include "mono.inc"

%include "aligned.inc"

  ; Byte-aligned mono: source byte expands independently into four planes.
 ; Output byte=(source AND (fg XOR bg)) XOR bg, where colour bits expand FF/00.
 ; Original colour-index ROP is then applied to destination; no per-pixel calls.
egc_mono_fast:
.row:
    mov bx,[ss:bp+8]
    add bx,[ss:bp-20]
    shl bx,1
    mov di,[cs:egc_rows+bx]
    mov ax,[ss:bp+6]
    shr ax,1
    shr ax,1
    shr ax,1
    add di,ax
    mov [ss:bp-24],di
    mov ds,[ss:bp+12]
    mov word [ss:bp-26],0
    mov dl,8
.plane:
    mov bx,[ss:bp-26]
    mov es,[cs:egc_reverse_planes+bx]
    mov al,[ss:bp-16]
    xor al,[ss:bp-18]
    xor bx,bx
    test al,dl
    jz .constant
    mov bh,0FFh
.constant:
    test [ss:bp-18],dl
    jz .coefficients
    mov bl,0FFh
.coefficients:
    mov si,[ss:bp-8]
    mov di,[ss:bp-24]
    mov cx,[ss:bp-4]
.byte:
    lodsb
    and al,bh
    xor al,bl
    cmp byte [ss:bp-14],08h
    je .and
    cmp byte [ss:bp-14],10h
    je .or
    cmp byte [ss:bp-14],18h
    je .xor
    jmp .store
.and:
    and al,[es:di]
    jmp .store
.or:
    or al,[es:di]
    jmp .store
.xor:
    xor al,[es:di]
.store:
    stosb
    loop .byte
    add word [ss:bp-26],2
    shr dl,1
    jnz .plane
    mov ax,[ss:bp-6]
    add [ss:bp-8],ax
    inc word [ss:bp-20]
    mov ax,[ss:bp-20]
    cmp ax,[ss:bp+16]
    jl .row
    EGC_EXIT

