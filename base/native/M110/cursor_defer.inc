 ; Physical cursor deferral only. Original logical nesting/callback remains.
 ; Eligible only on the original57F9 guard call, default bounded24x16
 ; save-under, stock current cursor and ordinary incoming COPY/no-trim/no-list.
native_cursor_hide_deferred:
    pushf
    cli
    pusha
    push ds
    push es
    mov bp,sp
    cld
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .normal
    cmp byte [cs:cursor_pending],0
    jne .normal
    cmp word [ss:bp+22],00C1h
    jne .normal
    mov ax,cs
    sub ax,03E38h
    cmp [ss:bp+24],ax
    jne .normal
    cmp byte [0F23h],1
    jne .normal
    cmp word [10B5h],0
    jne .normal
    cmp word [10B2h],0F26h
    jne .normal
    cmp word [0F26h],24
    jne .normal
    cmp word [0F28h],16
    jne .normal
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .normal
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    jne .normal
    mov ax,[0F1Ch]
    cmp ax,632
    ja .normal
    test ax,7
    jnz .normal
    mov dx,[0F1Eh]
    cmp dx,EGC_LOGICAL_HEIGHT-1
    ja .normal
    mov bx,[0F16h]
    mov [cs:cursor_old_x],bx
    and bx,0FFF8h
    cmp bx,ax
    jne .normal
    cmp dx,[0F18h]
    jne .normal
    mov [cs:cursor_old_y],dx
    mov [cs:cursor_left],ax
    mov [cs:cursor_top],dx
    add ax,23
    add dx,15
    mov [cs:cursor_right],ax
    mov [cs:cursor_bottom],dx
    mov si,10AAh
    mov di,cursor_old_masks
    mov cx,4
.save_masks:
    lodsw
    mov [cs:di],ax
    add di,2
    loop .save_masks
    dec byte [0F23h]
    mov byte [cs:cursor_pending],1
    pop es
    pop ds
    popa
    popf
    retf
.normal:
    pop es
    pop ds
    popa
    popf
     ; Replay overwritten original696E..6973 exactly; return or original tail.
    dec byte [0F23h]
    jnz .done
    push ax
    mov ax,cs
    sub ax,03D2Ch
    mov [cs:cursor_original_hide+2],ax
    pop ax
    jmp far [cs:cursor_original_hide]
.done:
    retf

 ; Original default cursor handler70C5. Show still selects the cursor and
 ; updates visibility using original68FA/6947. Only redundant default drawing
 ; is skipped; its original save-under remains valid until an overlapping access.
native_cursor_handler_deferred:
    cmp byte [cs:cursor_pending],0
    je .original
    EGC_ENTER 0
    pushf
    cli
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .flush
    mov ax,[ss:bp+6]
    and ax,3
    cmp ax,1
    jne .flush
    cmp byte [0F23h],0
    jne .flush
    cmp word [10B5h],0
    jne .flush
    cmp word [10B2h],0F26h
    jne .flush
    mov ax,[0F16h]
    cmp ax,[cs:cursor_old_x]
    jne .flush
    mov ax,[0F18h]
    cmp ax,[cs:cursor_old_y]
    jne .flush
    mov si,10AAh
    mov di,cursor_old_masks
    mov cx,4
.check_masks:
    lodsw
    cmp ax,[cs:di]
    jne .flush
    add di,2
    loop .check_masks
    mov byte [cs:cursor_pending],0
    popf
    EGC_EXIT
.flush:
    popf
    call cursor_flush
    pop es
    pop ds
    popa
    mov sp,bp
    pop bp
.original:
    push ax
    mov ax,cs
    sub ax,03D2Ch
    mov [cs:cursor_original_handler+2],ax
    pop ax
     ; Replay overwritten70C5..70CB before entering untouched70CC.
    push bp
    mov bp,sp
    les bx,[138Ch]
    jmp far [cs:cursor_original_handler]

 ; Near, fully preserving registers/flags including IF/DF. Clear pending before
 ; the guarded image writer recurses. The original logical visibility is <=0,
 ; so a mouse callback updates events/coordinates without painting.
cursor_flush:
    cmp byte [cs:cursor_pending],0
    je .done
    pushf
    pusha
    push ds
    push es
    mov byte [cs:cursor_pending],0
    mov ds,[cs:game_ds]
     ; Save-under is a single row-major 24x16 bitmap in the owned MONO set.
     ; Restore clipped screen edges directly, independent of current ROP state.
    mov si,0F2Ah
    mov dx,[cs:cursor_top]
    mov bx,[cs:cursor_left]
    shr bx,1
    shr bx,1
    shr bx,1
    mov ax,0B800h
    mov es,ax
    mov cx,16
.restore_row:
    cmp dx,398
    jae .restored
    push bx
    push cx
    mov di,dx
    shl di,1
    mov di,[di+013Ch]
    add di,bx
    mov cx,80
    sub cx,bx
    cmp cx,3
    jbe .width_ok
    mov cx,3
.width_ok:
    push si
    rep movsb
    pop si
    add si,3
    pop cx
    pop bx
    inc dx
    loop .restore_row
.restored:
    pop es
    pop ds
    popa
    popf
.done:
    ret

 ; AX/DX/BX/CX = inclusive left/top/right/bottom; caller saves registers.
 ; Signed extents are normalized by callers or conservatively flushed on overflow.
cursor_overlap:
    cmp ax,[cs:cursor_right]
    jg .done
    cmp dx,[cs:cursor_bottom]
    jg .done
    cmp bx,[cs:cursor_left]
    jl .done
    cmp cx,[cs:cursor_top]
    jl .done
    call cursor_flush
.done:
    ret

 ; Public inclusive rectangle and line endpoints in the live FAR-entry BP frame.
cursor_touch_rect:
    cmp byte [cs:cursor_pending],0
    je .done
    pushf
    pusha
    mov ax,[ss:bp+6]
    mov dx,[ss:bp+8]
    mov bx,[ss:bp+10]
    mov cx,[ss:bp+12]
    cmp ax,bx
    jle .xok
    xchg ax,bx
.xok:
    cmp dx,cx
    jle .yok
    xchg dx,cx
.yok:
    call cursor_overlap
    popa
    popf
.done:
    ret

 ; Called before the public image entry establishes its own frame.
cursor_touch_image:
    cmp byte [cs:cursor_pending],0
    je .done
    push bp
    mov bp,sp
    pushf
    pusha
    cmp word [ss:bp+14],09000h
    jae .flush                  ; source could alias VRAM: preserve original reads
    mov bx,[ss:bp+16]
    mov cx,[ss:bp+18]
    or bx,bx
    jle .out
    or cx,cx
    jle .out
    dec bx
    dec cx
    mov ax,[ss:bp+8]
    mov dx,[ss:bp+10]
    add bx,ax
    jo .flush
    add cx,dx
    jo .flush
    call cursor_overlap
    jmp .out
.flush:
    call cursor_flush
.out:
    popa
    popf
    pop bp
.done:
    ret

cursor_touch_public_tile:
    cmp byte [cs:cursor_pending],0
    je .done
    pushf
    pusha
    mov ax,[ss:bp+8]
    mov dx,[ss:bp+10]
    jmp cursor_tile_bounds
.done:
    ret
cursor_touch_map_tile:
    pushf
    pusha
cursor_tile_bounds:
    mov bx,ax
    mov cx,dx
    add bx,15
    jo .flush
    add cx,15
    jo .flush
    call cursor_overlap
    jmp .out
.flush:
    call cursor_flush
.out:
    popa
    popf
    ret

cursor_touch_sprite:
    cmp byte [cs:cursor_pending],0
    je .done
    pushf
    pusha
    mov ax,[ss:bp-2]
    mov dx,[ss:bp-4]
    mov bx,[ss:bp-32]
    mov cx,[ss:bp-30]
    call cursor_overlap
    popa
    popf
.done:
    ret

 ; Original694E near dispatcher continuation. A changed/custom selection must
 ; erase the deferred default cursor before entering any external cursor handler.
native_cursor_dispatch_deferred:
    cmp word [10B5h],0
    je .original
    call cursor_flush
.original:
    push ax
    mov ax,cs
    sub ax,03D2Ch
    mov [cs:cursor_original_dispatch+2],ax
    pop ax
    mov bx,[10B5h]
    and bx,bx
    jmp far [cs:cursor_original_dispatch]
