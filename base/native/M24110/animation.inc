 ; Bounded original animation-pair transaction. No heap or graphics page.
 ; Capture runs the real sprite iterator without pixel stores, retaining its
 ; exact frame selection, ordered source pointers and dirty-cache bookkeeping.
 ; Admitted map tiles are composed in 128B RAM before one opaque VRAM upload.
 ; Replay captured dirty-cache spans instead of repeating the sprite iterator.
native_animation_pair:
    push bp
    mov bp,sp
    push si
    push di
    mov byte [cs:animation_phase],0
    mov byte [cs:animation_rejected],0
    mov word [cs:animation_count],0
    mov word [cs:animation_dirty_count],0
    mov ax,cs
    sub ax,039D5h
    mov [cs:animation_map_ptr+2],ax
    mov ax,cs
    sub ax,03552h
    mov [cs:animation_sprite_ptr+2],ax
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .fallback
    cmp byte [29A6h],0
    jne .fallback
    cmp word [cs:tile_ready],1
    jne .fallback
    cmp word [2B52h],16
    jne .fallback
    cmp word [2B54h],16
    jne .fallback
    cmp byte [0F23h],0
    jne .fallback
    cmp byte [0EBBh],0
    jne .fallback
    mov ax,[cs:graphics_seg]
    cmp [0CCE8h],ax
    jne .fallback
    cmp word [0CCE6h],04887h
    jne .fallback
    cmp [0CD38h],ax
    jne .fallback
    cmp word [0CD36h],03D2Fh
    jne .fallback
    cmp word [0CD16h],native_tile
    jne .fallback
    mov ax,cs
    cmp [0CD18h],ax
    jne .fallback
    mov es,[cs:clip_seg]
    mov ax,[es:0C38h]
    or ax,[es:0C3Ah]
    jnz .fallback
    mov ax,[29E8h]
    cmp ax,624
    ja .fallback
    test ax,7
    jnz .fallback
    mov ax,[29E6h]
    cmp ax,EGC_LOGICAL_HEIGHT-16
    ja .fallback
    mov ax,[29ECh]
    cmp ax,639
    ja .fallback
    cmp ax,[29E8h]
    jb .fallback
    mov ax,[29EAh]
    cmp ax,EGC_LOGICAL_HEIGHT-1
    ja .fallback
    cmp ax,[29E6h]
    jb .fallback
    mov es,[059CEh]
    cmp byte [es:29BFh],0
    je .fallback
     ; No active moving object: ordinary pair, without capture work.
    mov es,[059D4h]
    mov si,2
    xor ax,ax
.active_scan:
    or ax,[es:si]
    add si,2
    cmp si,16
    jb .active_scan
    or ax,ax
    jz .fallback
     ; Bounded tile coverage avoids scanning descriptors in gaps between actors.
    push cs
    pop es
    mov di,animation_coverage
    mov cx,64
    xor ax,ax
    cld
    rep stosw
     ; Empty union; capture merges only viewport-qualified rounded tile bounds.
    mov word [cs:animation_union_x1],0FFFFh
    mov word [cs:animation_union_y1],0FFFFh
    mov word [cs:animation_union_x2],0
    mov word [cs:animation_union_y2],0
    mov byte [cs:animation_phase],1
    call far [cs:animation_sprite_ptr]
    cmp byte [cs:animation_rejected],0
    jne .fallback
.prepared:
    mov byte [cs:animation_phase],2
    call far [cs:animation_map_ptr]
    call animation_replay_dirty
.finished:
    mov byte [cs:animation_phase],0
    pop di
    pop si
    mov sp,bp
    pop bp
    cld
    retf
.fallback:
    mov byte [cs:animation_phase],0
    call far [cs:animation_map_ptr]
    call far [cs:animation_sprite_ptr]
    jmp .finished

 ; Capture the original iterator's already-computed dirty rectangle. Its signed
 ; IDIV rounding is retained (important at the left/top viewport boundary).
 ; Seven stock actors, each at most five by five cache cells. No per-cell hook.
 ; Near from the sprite helper after shape qualification; preserve its locals.
animation_capture_dirty:
    M24_SAVE_ALL
    push es
    cmp word [cs:animation_dirty_count],7
    jae .reject
    mov si,[ss:bp]
    mov ax,[ss:si-0Ch]
    mov dx,ax
    add dx,[ss:si-6]
    jo .reject
    mov bx,[ss:si-88h]
    mov cx,bx
    add cx,[ss:si-0Eh]
    jo .reject
    mov es,[059E2h]
    mov di,[es:29C4h]
    cmp di,40
    ja .reject
    dec di
    js .done
    cmp dx,di
    jle .x_end
    mov dx,di
.x_end:
    test ax,ax
    jns .x_start
    xor ax,ax
.x_start:
    cmp ax,dx
    jg .done
    mov es,[059E4h]
    mov di,[es:29C2h]
    cmp di,40
    ja .reject
    dec di
    js .done
    cmp cx,di
    jle .y_end
    mov cx,di
.y_end:
    test bx,bx
    jns .y_start
    xor bx,bx
.y_start:
    cmp bx,cx
    jg .done
    mov si,dx
    sub si,ax
    inc si                        ; column count
    sub cx,bx
    inc cx                        ; row count
    mov di,40
    mul di
    add ax,bx
    shl ax,1
    add ax,5CDAh
    mov dx,ax
    mov di,[cs:animation_dirty_count]
    shl di,1
    shl di,1
    shl di,1
    mov ax,[059E6h]
    mov [cs:animation_dirty_spans+di],ax
    mov [cs:animation_dirty_spans+di+2],dx
    mov [cs:animation_dirty_spans+di+4],cx
    mov [cs:animation_dirty_spans+di+6],si
    inc word [cs:animation_dirty_count]
.done:
    pop es
    M24_RESTORE_ALL
    ret
.reject:
    mov byte [cs:animation_rejected],1
    jmp .done

 ; The map consumes the initial dirty marks. Restore the exact same clipped
 ; spans for the next update, including actors entirely outside the viewport.
 ; Original E5EE's remaining persistent effects are its colour and COPY setters;
 ; original clipping was already restored by the capture and map calls.
animation_replay_dirty:
    M24_SAVE_ALL
    push es
    cld
    mov si,animation_dirty_spans
    mov dx,[cs:animation_dirty_count]
    or dx,dx
    jz .done
.span:
    mov es,[cs:si]
    mov di,[cs:si+2]
    mov bp,[cs:si+4]
    mov bx,[cs:si+6]
    mov ax,0FFFFh
.column:
    mov cx,bp
    rep stosw
    add di,80
    sub di,bp
    sub di,bp
    dec bx
    jnz .column
    add si,8
    dec dx
    jnz .span
.done:
    pop es
    M24_RESTORE_ALL
    xor ax,ax
    push ax
    push ax
    push word [cs:m24_literal_0]
    call far [0CCE6h]
    add sp,6
    call far [0CD36h]
    ret

 ; Enter from qualified native_sprite_composite.fast with its existing BP frame.
 ; Preserve rounded tile coverage: every current sprite pixel will be rebuilt
 ; by a wholly visible, allowed map tile before its final draw can be skipped.
animation_capture_sprite:
    cmp word [cs:animation_count],7
    jae .rejected
    mov ax,[ss:bp-2]
    cmp ax,[29E8h]
    jge .visible_left
    mov ax,[29E8h]
.visible_left:
    sub ax,[29E8h]
    jc .rejected
    and ax,0FFF0h
    add ax,[29E8h]
    mov di,ax                        ; rounded left
    mov bx,[ss:bp-32]
    cmp bx,[29ECh]
    jle .visible_right
    mov bx,[29ECh]
.visible_right:
    sub bx,[29E8h]
    or bx,15
    add bx,[29E8h]
    jc .rejected
    cmp bx,[29ECh]
    ja .rejected                     ; rounded right
    mov ax,[ss:bp-4]
    cmp ax,[29E6h]
    jge .visible_top
    mov ax,[29E6h]
.visible_top:
    sub ax,[29E6h]
    jc .rejected
    and ax,0FFF0h
    add ax,[29E6h]
    mov dx,ax                        ; rounded top
    mov ax,[ss:bp-30]
    cmp ax,[29EAh]
    jle .visible_bottom
    mov ax,[29EAh]
.visible_bottom:
    sub ax,[29E6h]
    or ax,15
    add ax,[29E6h]
    jc .rejected
    cmp ax,[29EAh]
    ja .rejected                     ; rounded bottom
     ; The real iterator has installed viewport/window intersections here.
    mov es,[cs:clip_seg]
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov cx,64
.clip:
    cmp si,0FFF8h
    ja .rejected
    cmp word [es:si],0FFFFh
    je .rejected
    cmp dx,[es:si]
    jl .next_clip
    cmp di,[es:si+2]
    jl .next_clip
    cmp ax,[es:si+4]
    jg .next_clip
    cmp bx,[es:si+6]
    jle .store
.next_clip:
    add si,8
    jc .rejected
    loop .clip
    jmp .rejected
.store:
    call animation_mark_coverage
     ; DI/DX/BX/AX still hold rounded left/top/right/bottom. A later source
     ; rejection disables the whole transaction, so no partial union is used.
    cmp di,[cs:animation_union_x1]
    jae .union_top
    mov [cs:animation_union_x1],di
.union_top:
    cmp dx,[cs:animation_union_y1]
    jae .union_right
    mov [cs:animation_union_y1],dx
.union_right:
    cmp bx,[cs:animation_union_x2]
    jbe .union_bottom
    mov [cs:animation_union_x2],bx
.union_bottom:
    cmp ax,[cs:animation_union_y2]
    jbe .union_done
    mov [cs:animation_union_y2],ax
.union_done:
     ; Captured source bytes must not alias transaction state or RAM scratch.
    mov ax,[ss:bp-10]
    mov dx,[ss:bp-12]
    mov cx,[ss:bp-36]
    call .source_separate
    jc .rejected
    mov ax,[ss:bp-14]
    mov dx,[ss:bp-34]
    mov cx,[ss:bp-36]
    shl cx,1
    shl cx,1
    call .source_separate
    jc .rejected
    mov ax,[cs:animation_count]
    mov bx,20
    mul bx
    mov di,ax
    add di,animation_descriptors
    mov ax,[ss:bp-2]
    mov [cs:di],ax
    mov ax,[ss:bp-4]
    mov [cs:di+2],ax
    mov ax,[ss:bp-32]
    mov [cs:di+4],ax
    mov ax,[ss:bp-30]
    mov [cs:di+6],ax
    mov ax,[ss:bp-16]
    mov [cs:di+8],ax
    mov ax,[ss:bp-10]
    mov [cs:di+10],ax
    mov ax,[ss:bp-12]
    mov [cs:di+12],ax
    mov ax,[ss:bp-14]
    mov [cs:di+14],ax
    mov ax,[ss:bp-34]
    mov [cs:di+16],ax
    mov ax,[ss:bp-8]
    mov [cs:di+18],ax
    inc word [cs:animation_count]
    EGC_EXIT
.rejected:
    mov byte [cs:animation_rejected],1
    EGC_EXIT
.source_separate:
    mov bx,ax
    shr bx,1
    shr bx,1
    shr bx,1
    shr bx,1
    add bx,dx
    add ax,cx
    dec ax
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    inc ax
    add ax,dx
    mov dx,cs
    cmp ax,dx
    jbe .source_ok
    add dx,(backend_image_end-$$+15)/16
    cmp bx,dx
    jae .source_ok
    stc
    ret
.source_ok:
    clc
    ret

 ; AX/DX/BX/DI = rounded bottom/top/right/left already inside viewport.
 ; At most four columns per stock actor. Preserve all input registers.
animation_mark_coverage:
    M24_SAVE_ALL
    sub ax,dx
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    inc ax
    mov bp,ax
    mov ax,bx
    sub ax,di
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    inc ax
    mov bx,di
    sub bx,[29E8h]
    mov si,bx
    push cx
    mov cl,7
    shr bx,cl
    pop cx
    shr si,1
    shr si,1
    shr si,1
    shr si,1
    and si,7
    mov cx,ax
    mov ax,1
    shl ax,cl
    dec ax
    mov cx,si
    shl ax,cl
    mov si,dx
    sub si,[29E6h]
    shr si,1
    shr si,1
    shr si,1
    shr si,1
    mov di,si
    shl si,1
    shl si,1
    add si,di
    add si,bx
.row:
    or [cs:animation_coverage+si],ax
    add si,5
    dec bp
    jnz .row
    M24_RESTORE_ALL
    ret

 ; Near from native_map_tile.copy, after its full-tile clip qualification.
 ; AX=x, DX=y; original tileID is saved by caller at its SP+2.
 ; CF1=composed/uploaded; CF0=no overlap, caller uses ordinary fast tile.
 ; AX/DX/BP and DS/ES preserved; BX/CX/SI may be scratch on coverage rejection.
 ; The map caller has already saved its tile ID and does not need these registers.
 ; IF unchanged, DFclear.
animation_try_tile:
     ; Every map tile shares the capture viewport grid. Its origin outside the
     ; rounded union cannot intersect a sprite. Reject without a frame/scan;
     ; no registers are clobbered and phase0 never reaches this check.
    cmp ax,[cs:animation_union_x1]
    jb .outside_union
    cmp ax,[cs:animation_union_x2]
    ja .outside_union
    cmp dx,[cs:animation_union_y1]
    jb .outside_union
    cmp dx,[cs:animation_union_y2]
    jbe .inside_union
.outside_union:
    clc
    ret
.inside_union:
     ; AX/DX remain the original tile origin on the ordinary-copy return.
    push ax
    mov bx,ax
    sub bx,[29E8h]
    mov cx,bx
    shr cx,1
    shr cx,1
    shr cx,1
    shr cx,1
    and cx,7
    push cx
    mov cl,7
    shr bx,cl
    pop cx
    mov si,dx
    sub si,[29E6h]
    shr si,1
    shr si,1
    shr si,1
    shr si,1
    mov ax,si
    shl si,1
    shl si,1
    add si,ax
    add si,bx
    mov al,1
    shl al,cl
    test [cs:animation_coverage+si],al
    pop ax
    jz .outside_union
    push bp
    mov bp,sp
    sub sp,28
    M24_SAVE_ALL
    push ds
    push es
    mov [ss:bp-2],ax
    mov [ss:bp-4],dx
    mov bx,animation_descriptors
    mov cx,[cs:animation_count]
    or cx,cx
    jz .unchanged
.find:
    call .intersects
    jc .background
    add bx,20
    loop .find
    jmp .unchanged
.background:
    mov bx,[ss:bp+6]
    shl bx,1
    shl bx,1
    shl bx,1
    push cs
    pop es
    mov di,animation_tile_buffer
    mov dx,4
.background_plane:
    mov ds,[cs:tile_index+bx]
    xor si,si
    mov cx,16
    rep movsw
    add bx,2
    dec dx
    jnz .background_plane
    mov word [ss:bp-8],animation_descriptors
    mov ax,[cs:animation_count]
    mov [ss:bp-24],ax
.descriptor:
    mov bx,[ss:bp-8]
    call .intersects
    jnc .next_descriptor
    mov ax,[ss:bp-2]
    sub ax,[cs:bx]
    mov cx,ax
    and cx,7
    mov ch,0FFh
    shl ch,cl
    not ch
    mov [ss:bp-16],cx
    sar ax,1
    sar ax,1
    sar ax,1
    mov [ss:bp-14],ax
    mov ax,[cs:bx+8]
    mov [ss:bp-26],ax
     ; Intersection guarantees source byte index -2..rowbytes-1. Select its
     ; bounded edge layout once; each following row reads only valid bytes.
    mov ax,[ss:bp-14]
    mov dx,.extract_middle
    cmp ax,0
    jl .left_edge
    mov cx,[ss:bp-26]
    sub cx,2
    cmp ax,cx
    jb .extract_selected
    mov dx,.extract_right2
    je .extract_selected
    mov dx,.extract_right1
    jmp .extract_selected
.left_edge:
    mov dx,.extract_left1
    cmp ax,-1
    je .extract_selected
    mov dx,.extract_left2
.extract_selected:
    mov [ss:bp-28],dx
     ; Clip the row interval once and advance source offsets by stride.
     ; Avoid a multiply and two bounds tests for every sprite/tile row.
    mov bx,[ss:bp-8]
    mov ax,[ss:bp-4]
    mov dx,0
    sub ax,[cs:bx+2]
    jns .row_start
    neg ax
    mov dx,ax
    xor ax,ax
.row_start:
    mov [ss:bp-10],dx
    mul word [ss:bp-26]
    mov [ss:bp-12],ax
    mov ax,[cs:bx+6]
    sub ax,[ss:bp-4]
    inc ax
    cmp ax,16
    jle .row_end
    mov ax,16
.row_end:
    mov [ss:bp-20],ax
.row:
    mov bx,[ss:bp-8]
    mov ax,[ss:bp-12]
    mov ds,[cs:bx+12]
    add ax,[cs:bx+10]
    mov bx,ax
    mov dl,0FFh
    call word [ss:bp-28]
    mov [ss:bp-18],ax
    mov ax,[ss:bp-10]
    mov dx,ax
    and ax,3
    shl ax,1
    shl ax,1
    shl ax,1
    shr dx,1
    shr dx,1
    shl dx,1
    add ax,dx
    mov [ss:bp-22],ax
     ; Source is I/R/G/B; destination planes are B/G/R/I. Prepare the
     ; blue pointer once, then move backwards one source plane per output.
    mov bx,[ss:bp-8]
    mov ds,[cs:bx+16]
    mov ax,[ss:bp-12]
    shl ax,1
    shl ax,1
    add ax,[cs:bx+14]
    mov dx,[ss:bp-26]
    mov cx,dx
    shl dx,1
    add dx,cx
    add ax,dx
    mov bx,ax
    mov di,[ss:bp-22]
%assign ANIM_PLANE 0
%rep 4
    xor dl,dl
    call word [ss:bp-28]
    mov dx,[cs:animation_tile_buffer+di+ANIM_PLANE*32]
    and dx,[ss:bp-18]
    or dx,ax
    mov [cs:animation_tile_buffer+di+ANIM_PLANE*32],dx
%if ANIM_PLANE < 3
    sub bx,[ss:bp-26]
%endif
%assign ANIM_PLANE ANIM_PLANE+1
%endrep
.next_row:
    mov ax,[ss:bp-26]
    add [ss:bp-12],ax
    inc word [ss:bp-10]
    mov ax,[ss:bp-10]
    cmp ax,[ss:bp-20]
    jl .row
.next_descriptor:
    add word [ss:bp-8],20
    dec word [ss:bp-24]
    jnz .descriptor
.composed:
     ; Exactly64 words, in the same plane/bank/row order as the ordinary tile.
    push cs
    pop ds
    mov ax,[ss:bp-2]
    shr ax,1
    shr ax,1
    shr ax,1
    mov si,[ss:bp-4]
    shl si,1
    mov dx,[cs:egc_rows+si]
    add dx,ax
    mov cx,[cs:egc_rows+si+2]
    add cx,ax
    mov bx,[cs:egc_rows+si+6]
    add bx,ax
    add ax,[cs:egc_rows+si+4]
    mov si,animation_tile_buffer
%assign ANIM_UPLOAD_PLANE 0
%rep 4
    mov di,0A000h+ANIM_UPLOAD_PLANE*0800h
    mov es,di
%assign ANIM_UPLOAD_BANK 0
%rep 4
%if ANIM_UPLOAD_BANK = 0
    mov di,dx
%elif ANIM_UPLOAD_BANK = 1
    mov di,cx
%elif ANIM_UPLOAD_BANK = 2
    mov di,ax
%else
    mov di,bx
%endif
    movsw
%if ANIM_UPLOAD_PLANE = 0 && ANIM_UPLOAD_BANK = 0
.written:
%endif
    add di,78
    movsw
    add di,78
    movsw
    add di,78
    movsw
%assign ANIM_UPLOAD_BANK ANIM_UPLOAD_BANK+1
%endrep
%assign ANIM_UPLOAD_PLANE ANIM_UPLOAD_PLANE+1
%endrep
    pop es
    pop ds
    M24_RESTORE_ALL
    mov sp,bp
    pop bp
    cld
    stc
    ret
.unchanged:
    pop es
    pop ds
    M24_RESTORE_ALL
    mov sp,bp
    pop bp
    cld
    clc
    ret
.intersects:
    mov ax,[ss:bp-2]
    cmp ax,[cs:bx+4]
    jg .no
    add ax,15
    cmp ax,[cs:bx]
    jl .no
    mov ax,[ss:bp-4]
    cmp ax,[cs:bx+6]
    jg .no
    add ax,15
    cmp ax,[cs:bx+2]
    jl .no
    stc
    ret
.no:
    clc
    ret
.extract_middle:
    mov si,[ss:bp-14]
    mov ax,[bx+si]
    mov dl,[bx+si+2]
    jmp .extract_shift
.extract_left2:
    mov al,dl
    mov ah,dl
    mov dl,[bx]
    jmp .extract_shift
.extract_left1:
    mov al,dl
    mov ah,[bx]
    mov dl,[bx+1]
    jmp .extract_shift
.extract_right2:
    mov si,[ss:bp-14]
    mov ax,[bx+si]
    jmp .extract_shift
.extract_right1:
    mov si,[ss:bp-14]
    mov al,[bx+si]
    mov ah,dl
.extract_shift:
     ; ROL puts byte1's high bits into byte0. Replace byte1's low carry
     ; bits with byte2's high bits. CH=(1<<shift)-1, including zero shift.
     ; SI/CX/DX are dead at both callers; outer PUSHA preserves the API.
    mov cx,[ss:bp-16]
    rol ax,cl
    rol dl,cl
    xor dl,ah
    and dl,ch
    xor ah,dl
    ret

 ; A fully clipped stock actor is not a transaction failure. Original iterator
 ; bookkeeping has already run. Prove no intersection with any allowed rectangle
 ; in its bounded, well-formed terminated list; malformed/wrapped lists reject.
animation_capture_invisible:
    M24_SAVE_ALL
    push es
    mov ax,[ss:bp-2]
    mov dx,[ss:bp-4]
    mov bx,[ss:bp-6]
    mov di,[ss:bp-8]
    dec bx
    dec di
    add bx,ax
    jo .unknown
    add di,dx
    jo .unknown
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    je .unknown
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov cx,64
.clip:
    cmp si,0FFFEh
    ja .unknown
    cmp word [es:si],0FFFFh
    je .invisible
    cmp si,0FFF8h
    ja .unknown
    push ax
    mov ax,[es:si]
    cmp ax,[es:si+4]
    pop ax
    jg .unknown
    push ax
    mov ax,[es:si+2]
    cmp ax,[es:si+6]
    pop ax
    jg .unknown
    cmp ax,[es:si+6]
    jg .next
    cmp dx,[es:si+4]
    jg .next
    cmp bx,[es:si+2]
    jl .next
    cmp di,[es:si]
    jl .next
    jmp .unknown
.next:
    add si,8
    jc .unknown
    loop .clip
.unknown:
    pop es
    M24_RESTORE_ALL
    clc
    ret
.invisible:
    pop es
    M24_RESTORE_ALL
    stc
    ret
