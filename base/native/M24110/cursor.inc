 ; Default-cursor mask block only. FAR entry, DS=game DGROUP, DI=x, SI=y.
 ; Original save-under, visibility nesting, custom dispatch and clip-list lifetime
 ; remain outside this function. No shared per-call state or image caches.
 ; On return ROP is XOR(18h), as after the original second pass; original718E
 ; restores COPY and saved colours. Existing EGC_ENTER/EXIT and backend imports
 ; game_ds,graphics_seg,clip_seg,egc_rows,egc_reverse_planes are required.
native_cursor_masks:
    EGC_ENTER 32
    mov [ss:bp-28],di
    mov [ss:bp-30],si
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .fallback
    cmp word [10B5h],0
    jne .fallback
    cmp byte [0124h],0Fh       ; caller often supplies wordFF0Fh
    jne .fallback
    cmp byte [0126h],0
    jne .fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .fallback
    cmp di,624
    ja .fallback
    cmp si,EGC_LOGICAL_HEIGHT-16
    ja .fallback
     ; Default handler70C5 temporarily installs this single fullscreen list.
    mov es,[cs:clip_seg]
    cmp word [es:0C38h],147Eh
    jne .fallback
    mov ax,ds
    cmp [es:0C3Ah],ax
    jne .fallback
    cmp word [147Eh],0
    jne .fallback
    cmp word [1480h],0
    jne .fallback
    cmp word [1482h],EGC_LOGICAL_HEIGHT-1
    jne .fallback
    cmp word [1484h],639
    jne .fallback
    cmp word [1486h],0FFFFh
    jne .fallback
    les bx,[10AAh]
    cmp bx,0FFDCh
    ja .fallback
    cmp word [es:bx],16
    jne .fallback
    cmp word [es:bx+2],16
    jne .fallback
    add bx,4
    mov [ss:bp-6],bx
    mov [ss:bp-10],es
    les bx,[10AEh]
    cmp bx,0FFDCh
    ja .fallback
    cmp word [es:bx],16
    jne .fallback
    cmp word [es:bx+2],16
    jne .fallback
    mov ax,es
    cmp ax,[ss:bp-10]
    jne .fallback
    add bx,4
    mov [ss:bp-8],bx
.fast:
    mov ax,di
    mov cx,ax
    and cx,7
    mov [ss:bp-16],cx
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-14],ax         ; destination byte column
    mov ax,si
    shl ax,1
    mov [ss:bp-12],ax         ; egc_rows byte index
    mov word [ss:bp-26],16
    mov bx,0FFFFh
    shr bl,cl
    mov [ss:bp-18],bx         ; affected bits of first destination word
    mov si,[ss:bp-6]
    mov bx,[ss:bp-8]
    mov ds,[ss:bp-10]
    or cl,cl
    jz .aligned_row
.shifted_row:
    mov cl,[ss:bp-16]
    lodsw
    mov dx,[bx]
    add bx,2
    ror ax,cl
    ror dx,cl
    mov [ss:bp-20],al
    mov [ss:bp-22],dl
    mov cx,[ss:bp-18]
    not cx
    or ax,cx                  ; outside first-word bits become AND1
    not cx
    and dx,cx                 ; outside first-word bits become XOR0
    or [ss:bp-20],cl           ; outside third-byte bits become AND1
    not cl
    and [ss:bp-22],cl          ; outside third-byte bits become XOR0
    mov di,[ss:bp-12]
    mov di,[cs:egc_rows+di]
    add di,[ss:bp-14]
%assign CF_PLANE 0
%rep 4
    mov es,[cs:egc_reverse_planes+CF_PLANE*2]
    mov cx,[es:di]
    and cx,ax
    xor cx,dx
    mov [es:di],cx
    mov cl,[es:di+2]
    and cl,[ss:bp-20]
    xor cl,[ss:bp-22]
    mov [es:di+2],cl
%assign CF_PLANE CF_PLANE+1
%endrep
    add word [ss:bp-12],2
    dec word [ss:bp-26]
    jnz .shifted_row
    jmp .fast_done
.aligned_row:
    lodsw
    mov dx,[bx]
    add bx,2
    mov di,[ss:bp-12]
    mov di,[cs:egc_rows+di]
    add di,[ss:bp-14]
%assign CF_PLANE 0
%rep 4
    mov es,[cs:egc_reverse_planes+CF_PLANE*2]
    mov cx,[es:di]
    and cx,ax
    xor cx,dx
    mov [es:di],cx
%assign CF_PLANE CF_PLANE+1
%endrep
    add word [ss:bp-12],2
    dec word [ss:bp-26]
    jnz .aligned_row
.fast_done:
    mov ds,[cs:game_ds]
    mov byte [011Bh],18h
    EGC_EXIT
.fallback:
     ; Reproduce the original two four-argument header-wrapper calls. CD22 is
     ; the six-argument inner region wrapper and must not be called directly.
    mov word [ss:bp-4],004Bh
    mov ax,[cs:graphics_seg]
    mov [ss:bp-2],ax
    call far [0CD32h]
    les ax,[10AAh]
    push es
    push ax
    push word [ss:bp-30]
    push word [ss:bp-28]
    call far [ss:bp-4]
    add sp,8
    call far [0CD2Eh]
    les ax,[10AEh]
    push es
    push ax
    push word [ss:bp-30]
    push word [ss:bp-28]
    call far [ss:bp-4]
    add sp,8
    EGC_EXIT
