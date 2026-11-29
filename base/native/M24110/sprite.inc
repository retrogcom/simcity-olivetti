 ; Original E8FD..E951 moving-sprite block. FAR entry with original caller BP.
 ; Preserve original cache invalidation, slot ordering, window/cursor lifecycle.
 ; Fast path fuses monochrome AND and IRGB OR byte/word writes. Stock32/48px,
 ; conventional-RAM sources fitting one 64KiB view, whole allowed rectangle only.
 ; No shared state, no I/O, bounded70-byte entry frame; IF unchanged, DFclear.
 ; Rejected contracts execute both original wrappers and their ROP setters.
native_sprite_composite:
    EGC_ENTER 48
    cmp byte [cs:animation_phase],3
    je .transaction_skip
    mov bx,[ss:bp]
    mov ax,[ss:bx-008Eh]
    mov [ss:bp-2],ax
    mov ax,[ss:bx-0090h]
    mov [ss:bp-4],ax
    mov ax,[ss:bx-009Ch]
    mov [ss:bp-6],ax
    mov ax,[ss:bx-00A0h]
    mov [ss:bp-8],ax
    mov ax,[ss:bx-000Ah]
    mov [ss:bp-10],ax
    mov ax,[ss:bx-0008h]
    mov [ss:bp-12],ax
    mov es,[059EAh]
    mov si,[ss:bx-0092h]
    shl si,1
    shl si,1
    mov ax,[es:si+58E2h]
    add ax,[ss:bx-4]
    mov [ss:bp-14],ax
    mov ax,[es:si+58E4h]
    mov [ss:bp-34],ax           ; independent colour segment for fallback
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .fallback
    cmp byte [0124h],0Fh
    jne .fallback
    cmp byte [0126h],0
    jne .fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .fallback
     ; Custom dispatches retain their exact original calls.
    mov ax,[cs:graphics_seg]
    cmp [0CD24h],ax
    jne .fallback
    cmp [0CD1Ch],ax
    jne .fallback
    cmp [0CD34h],ax
    jne .fallback
    cmp [0CD2Ch],ax
    jne .fallback
    cmp word [0CD22h],04062h
    jne .fallback
    cmp word [0CD1Ah],03D35h
    jne .fallback
    cmp word [0CD32h],03D2Bh
    jne .fallback
    cmp word [0CD2Ah],03D23h
    jne .fallback
    mov ax,[ss:bp-6]
    cmp ax,[ss:bp-8]
    jne .fallback
    cmp ax,32
    je .shape_ok
    cmp ax,48
    jne .fallback
.shape_ok:
    cmp byte [cs:animation_phase],1
    jne .capture_checked
    call animation_capture_dirty
    call animation_capture_invisible
    jnc .capture_checked
    EGC_EXIT
.capture_checked:
    cmp byte [cs:animation_phase],1
    je .source_bounds
    mov dx,640
    sub dx,ax
    cmp [ss:bp-2],dx
    ja .fallback
    mov dx,EGC_LOGICAL_HEIGHT
    sub dx,ax
    cmp [ss:bp-4],dx
    ja .fallback
.source_bounds:
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-16],ax           ; monochrome row stride4/6
    mul word [ss:bp-8]
    mov [ss:bp-36],ax           ; monochrome total128/288
    mov dx,[ss:bp-12]
    cmp dx,0A000h
    jae .fallback
    cmp word [ss:bp-34],0A000h
    jae .fallback
     ; Segment end exactly10000 is allowed, but no wrapped subsequent read.
    add ax,[ss:bp-10]
    jnc .mask_end
    or ax,ax
    jnz .fallback
.mask_end:
    mov bx,ax
    mov ax,[ss:bp-36]
    shl ax,1
    shl ax,1
    add ax,[ss:bp-14]
    jnc .colour_end
    or ax,ax
    jnz .fallback
.colour_end:
     ; Physical endpoints must stay below the VRAM aperture. A zero wrapped
     ; endpoint represents65536, therefore ceil(end/16)=1000h.
    mov cx,ax
    dec cx
    shr cx,1
    shr cx,1
    shr cx,1
    shr cx,1
    inc cx
    add cx,[ss:bp-34]
    cmp cx,0A000h
    ja .fallback
    mov cx,bx
    dec cx
    shr cx,1
    shr cx,1
    shr cx,1
    shr cx,1
    inc cx
    add cx,dx
    cmp cx,0A000h
    ja .fallback
    mov ax,[ss:bp-2]
    add ax,[ss:bp-6]
    jo .fallback
    dec ax
    mov [ss:bp-32],ax
    mov ax,[ss:bp-4]
    add ax,[ss:bp-8]
    jo .fallback
    dec ax
    mov [ss:bp-30],ax
    cmp byte [cs:animation_phase],1
    je .source_window
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    je .source_window
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov cx,64
.clip:
    cmp si,0FFFEh
    ja .fallback
    cmp word [es:si],0FFFFh
    je .fallback
    cmp si,0FFF8h
    ja .fallback
    mov ax,[es:si]
    cmp ax,[es:si+4]
    jg .fallback
    mov ax,[es:si+2]
    cmp ax,[es:si+6]
    jg .fallback
    mov ax,[ss:bp-4]
    cmp ax,[es:si]
    jl .next_clip
    mov ax,[ss:bp-2]
    cmp ax,[es:si+2]
    jl .next_clip
    mov ax,[ss:bp-30]
    cmp ax,[es:si+4]
    jg .next_clip
    mov ax,[ss:bp-32]
    cmp ax,[es:si+6]
    jle .source_window
.next_clip:
    add si,8
    jc .fallback
    loop .clip
    jmp .fallback
.source_window:
     ; Keep each original offset/end and physical-end contract above. Different
     ; raw far pointers may still name payloads fitting one conventional 64KiB
     ; view. Stage both normalized pointers in registers: rejection must retain
     ; the original source locals used by the two original fallback calls.
    mov dx,[ss:bp-12]
    cmp dx,[ss:bp-34]
    je .fast
    mov bx,[ss:bp-10]
    mov ax,bx
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add dx,ax
    jc .fallback
    and bx,15
    mov si,[ss:bp-34]
    mov di,[ss:bp-14]
    mov ax,di
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add si,ax
    jc .fallback
    and di,15
    cmp dx,si
    ja .colour_first
    sub si,dx
    cmp si,0FFFh
    ja .fallback
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    add di,si
    jmp .window_ends
.colour_first:
    sub dx,si
    cmp dx,0FFFh
    ja .fallback
    shl dx,1
    shl dx,1
    shl dx,1
    shl dx,1
    add bx,dx
    mov dx,si
.window_ends:
    mov ax,[ss:bp-36]
    add ax,bx
    jnc .window_mask_end
    or ax,ax
    jnz .fallback
.window_mask_end:
    mov ax,[ss:bp-36]
    shl ax,1
    shl ax,1
    add ax,di
    jnc .window_commit
    or ax,ax
    jnz .fallback
.window_commit:
    mov [ss:bp-10],bx
    mov [ss:bp-12],dx
    mov [ss:bp-14],di
    mov [ss:bp-34],dx
.fast:
    cmp byte [cs:animation_phase],1
    je animation_capture_sprite
    call cursor_touch_sprite
    mov byte [011Bh],10h        ; original second pass ends in OR
    mov ax,[ss:bp-2]
    mov cx,ax
    and cx,7
    mov [ss:bp-20],cx
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-24],ax
    mov ax,[ss:bp-4]
    shl ax,1
    mov [ss:bp-22],ax
    mov ax,[ss:bp-8]
    mov [ss:bp-18],ax
    mov ax,[ss:bp-16]
    shl ax,1
    shl ax,1
    mov [ss:bp-28],ax
    mov ds,[ss:bp-12]
    or cx,cx
    jnz .shifted_row
.aligned_row:
    mov bx,[ss:bp-22]
    mov di,[cs:egc_rows+bx]
    add di,[ss:bp-24]
    mov [ss:bp-26],di
    mov word [ss:bp-38],0
    mov bx,[ss:bp-14]
.aligned_plane:
    mov di,[ss:bp-38]
    mov es,[cs:egc_reverse_planes+di]
    mov di,[ss:bp-26]
    mov si,[ss:bp-10]
     ; Fixed stock widths allow exact 2/3-word accesses without a word loop.
%assign SPRITE_WORD_OFFSET 0
%rep 2
    lodsw
    and ax,[es:di+SPRITE_WORD_OFFSET]
    or ax,[bx]
    mov [es:di+SPRITE_WORD_OFFSET],ax
%if SPRITE_WORD_OFFSET = 0
.aligned_written:
%endif
    add bx,2
%assign SPRITE_WORD_OFFSET SPRITE_WORD_OFFSET+2
%endrep
    cmp word [ss:bp-16],6
    jne .aligned_plane_done
    lodsw
    and ax,[es:di+4]
    or ax,[bx]
    mov [es:di+4],ax
    add bx,2
.aligned_plane_done:
    add word [ss:bp-38],2
    cmp word [ss:bp-38],8
    jb .aligned_plane
    call .next_row
    jnz .aligned_row
    jmp .done
.shifted_row:
     ; Shift the shared AND mask once for all four planes. Outside bits are1.
    mov si,[ss:bp-10]
    lea bx,[bp-48]
    mov cx,[ss:bp-20]
    mov ch,[ss:bp-16]
    mov dh,0FFh
.mask_bytes:
    lodsb
    mov ah,dh
    mov dh,al
    shr ax,cl
    mov [ss:bx],al
    inc bx
    dec ch
    jnz .mask_bytes
    mov ah,dh
    mov al,0FFh
    shr ax,cl
    mov [ss:bx],al
.mask_ready:
    mov bx,[ss:bp-22]
    mov di,[cs:egc_rows+bx]
    add di,[ss:bp-24]
    mov [ss:bp-26],di
    mov word [ss:bp-38],0
    mov si,[ss:bp-14]
    mov ch,0FFh
    shr ch,cl                  ; invariant source-word low-bit mask
.shifted_plane:
    mov bx,[ss:bp-38]
    mov es,[cs:egc_reverse_planes+bx]
    mov di,[ss:bp-26]
     ; ROR leaves the next word's carry in AL's high bits. Replace those bits
     ; with the preceding carry before combining with the prepared AND mask.
     ; Exact LODSW pairs consume only the admitted 4/6 source bytes per plane.
%assign SPRITE_WORD_OFFSET 0
%rep 2
    lodsw
    ror ax,cl
%if SPRITE_WORD_OFFSET = 0
    mov bh,al                  ; first word has no preceding colour carry
    and al,ch
    xor bh,al
%else
    mov dl,al
    and al,ch
    xor dl,al
    or al,bh
    mov bh,dl
%endif
    mov dx,[ss:bp-48+SPRITE_WORD_OFFSET]
    and dx,[es:di]
    or dx,ax
    mov [es:di],dx
%if SPRITE_WORD_OFFSET = 0
.shifted_written:
%endif
    add di,2
%assign SPRITE_WORD_OFFSET SPRITE_WORD_OFFSET+2
%endrep
    cmp word [ss:bp-16],6
    jne .shifted_short_tail
    lodsw
    ror ax,cl
    mov dl,al
    and al,ch
    xor dl,al
    or al,bh
    mov bh,dl
    mov dx,[ss:bp-44]
    and dx,[es:di]
    or dx,ax
    mov [es:di],dx
    add di,2
    mov al,[ss:bp-42]
    jmp .shifted_tail
.shifted_short_tail:
    mov al,[ss:bp-44]
.shifted_tail:
    and al,[es:di]
    or al,bh
    mov [es:di],al
    add word [ss:bp-38],2
    cmp word [ss:bp-38],8
    jb .shifted_plane
    call .next_row
    jnz .shifted_row
.done:
    EGC_EXIT
.next_row:
    mov ax,[ss:bp-16]
    add [ss:bp-10],ax
    mov ax,[ss:bp-28]
    add [ss:bp-14],ax
    add word [ss:bp-22],2
    dec word [ss:bp-18]
    ret
.fallback:
    cmp byte [cs:animation_phase],1
    je animation_capture_sprite.rejected
     ; Original parameter and call order, including custom function pointers.
    call far [0CD32h]
    push word [ss:bp-8]
    push word [ss:bp-6]
    push word [ss:bp-12]
    push word [ss:bp-10]
    push word [ss:bp-4]
    push word [ss:bp-2]
    call far [0CD22h]
    add sp,12
    call far [0CD2Ah]
    push word [ss:bp-8]
    push word [ss:bp-6]
    mov bx,[ss:bp]
    mov es,[059EAh]
    mov si,[ss:bx-0092h]
    shl si,1
    shl si,1
    mov ax,[es:si+58E2h]
    add ax,[ss:bx-4]
    push word [es:si+58E4h]
    push ax
    push word [ss:bp-4]
    push word [ss:bp-2]
    call far [0CD1Ah]
    add sp,12
    EGC_EXIT
.transaction_skip:
    mov byte [011Bh],10h
    EGC_EXIT
