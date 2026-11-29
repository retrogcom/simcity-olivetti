 ; Original odd-mode E953..E9A7 actor block. Capture stock one-plane sources.
 ; Fallback preserves the two original CD22 AND/OR calls and their ordering.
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
    cmp word [0128h],0
    jne .fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .fallback
     ; Match the one-plane wrappers and original Hercules ROP setters.
    mov ax,cs
    cmp [0CD24h],ax
    jne .fallback
    cmp [0CD1Ch],ax
    jne .fallback
    cmp word [0CD22h],native_mask
    jne .fallback
    cmp word [0CD1Ah],native_image
    jne .fallback
    mov ax,[cs:graphics_seg]
    cmp [0CD34h],ax
    jne .fallback
    cmp [0CD2Ch],ax
    jne .fallback
    cmp word [0CD32h],0206Ah
    jne .fallback
    cmp word [0CD2Ah],02087h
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
    cmp byte [cs:animation_phase],1
    je animation_capture_sprite
    jmp .fallback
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
    call far [0CD22h]
    add sp,12
    EGC_EXIT
.transaction_skip:
    call far [0CD2Ah]
    EGC_EXIT
