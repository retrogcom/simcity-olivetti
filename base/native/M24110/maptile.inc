 ; Private original main-map tile dispatch. FAR no stack arguments.
 ; SI=resolved tile ID, AX=x, DX=y, DS=game DGROUP; original parent BP live.
 ; Preserve SI, parent BP, DS and balanced SS:SP. Clear DF; preserve IF.
 ; AX/BX/CX/DX/DI/ES are dead at original A162 and are scratch here.
 ; Public native_tile remains unchanged. Unknown/custom cases use currentCD16.
native_map_tile:
    push bp
    push si
    push ds
    cld
    cmp byte [cs:cursor_pending],0
    je .cursor_checked
    cmp dx,[cs:cursor_bottom]
    jg .cursor_checked
    cmp ax,[cs:cursor_right]
    jg .cursor_checked
     ; The saved cursor can be beyond the tile on either axis (gray borders).
     ; Reject those non-overlaps without a PUSHA/POPA helper on every map tile.
    mov bx,ax
    add bx,15
    jo .cursor_touch
    cmp bx,[cs:cursor_left]
    jl .cursor_checked
    mov bx,dx
    add bx,15
    jo .cursor_touch
    cmp bx,[cs:cursor_top]
    jl .cursor_checked
.cursor_touch:
    call cursor_touch_map_tile
.cursor_checked:
    cmp byte [cs:map_batch_ready],1
    je .certified
    cmp word [0CD16h],native_tile
    jne .fallback
    mov bx,cs
    cmp [0CD18h],bx
    jne .fallback
    cmp word [cs:tile_ready],1
    jne .done
    cmp si,955
    ja .done
    cmp word [012Ah],0
    jne .fallback
    cmp word [012Ch],0
    jne .fallback
    cmp ax,624
    ja .fallback
    test ax,7
    jnz .fallback
    cmp dx,EGC_LOGICAL_HEIGHT-16
    ja .fallback
    mov bx,[cs:clip_seg]
    mov es,bx
    cmp word [es:0C3Ah],0
    jne .clip_active
.certified:
    cmp si,955
    ja .done
.copy:
    cmp byte [cs:animation_phase],2
    jne .ordinary_copy
    call animation_try_tile
    jc .done
.ordinary_copy:
    mov bx,sp
    mov bx,[ss:bx+2]
    shl bx,1
    shl bx,1
    shl bx,1
    shr ax,1
    shr ax,1
    shr ax,1
    mov si,dx
    shl si,1
     ; Keep four bank destinations in registers. Parent BP and the resolved
     ; tile ID were saved at entry; no fallback remains after this point.
    mov dx,[cs:egc_rows+si]
    add dx,ax
    mov cx,[cs:egc_rows+si+2]
    add cx,ax
    mov bp,[cs:egc_rows+si+6]
    add bp,ax
    add ax,[cs:egc_rows+si+4]
%assign TI_PLANE 0
%rep 4
    mov ds,[cs:tile_index+bx+TI_PLANE*2]
    mov di,0A000h+TI_PLANE*0800h
    mov es,di
    xor si,si
%assign TI_GROUP 0
%rep 4
%if TI_GROUP = 0
    mov di,dx
%elif TI_GROUP = 1
    mov di,cx
%elif TI_GROUP = 2
    mov di,ax
%else
    mov di,bp
%endif
    movsw
    add di,78
    movsw
    add di,78
    movsw
    add di,78
    movsw
%assign TI_GROUP TI_GROUP+1
%endrep
%assign TI_PLANE TI_PLANE+1
%endrep
    jmp .done

.clip_active:
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov bx,ax
    add bx,15                     ; tile right inclusive
    mov di,dx
    add di,15                     ; tile bottom inclusive
    mov cx,64                     ; CL bounded records, CH any intersection
.clip_scan:
    cmp si,0FFFEh
    ja .fallback                  ; even the sentinel word would wrap
    cmp word [es:si],0FFFFh
    je .clip_end
    cmp si,0FFF8h
    ja .fallback                  ; complete rectangle must fit this segment
     ; Malformed rectangles conservatively use the original region routine.
    mov bp,[es:si]
    cmp bp,[es:si+4]
    jg .fallback
    mov bp,[es:si+2]
    cmp bp,[es:si+6]
    jg .fallback
    cmp dx,[es:si]
    jl .clip_intersection
    cmp ax,[es:si+2]
    jl .clip_intersection
    cmp di,[es:si+4]
    jg .clip_intersection
    cmp bx,[es:si+6]
    jg .clip_intersection
    jmp .copy                     ; one allowed rectangle covers every tilepixel
.clip_intersection:
    cmp di,[es:si]
    jl .clip_next
    cmp bx,[es:si+2]
    jl .clip_next
    cmp dx,[es:si+4]
    jg .clip_next
    cmp ax,[es:si+6]
    jg .clip_next
    mov ch,1
.clip_next:
    add si,8
    jc .fallback                  ; unexamined data after offset wrap is unknown
    dec cl
    jnz .clip_scan
    jmp .fallback                 ; bound reached without a terminal decision
.clip_end:
    test ch,ch
    jnz .partial        ; reuse the validated public partial engine
.culled:
    jmp .done                     ; original opaque draw would affect no pixels

.partial:
     ; Recreate exactly the ordinary public FAR cdecl frame. Its partial
     ; engine revalidates the bounded list and returns through native_tile.done.
    mov bp,sp
    push dx
    push ax
    push word [ss:bp+2]
    push cs
    call .partial_frame
    add sp,6
    jmp .done
.partial_frame:
    push bp
    mov bp,sp
    M24_SAVE_ALL
    push ds
    push es
    cld
    jmp native_tile_partial
.fallback:
    call cursor_flush
     ; No qualification changes AX/DX; the original ID is saved at SP+2.
    mov bp,sp
    push dx
    push ax
    push word [ss:bp+2]
    call far [0CD16h]
    add sp,6
.done:
    pop ds
    pop si
    pop bp
    cld
    retf
native_map_tile_end:

 ; Original map loop9FD6: certify only its fixed16px, fully visible rectangular
 ; batch. No callbacks inside the original loop can change clipping/dispatch;
 ; the original mouse visibility is hidden. The matching A1AC hook clears it.
 ; Unqualified state keeps the complete per-tile checks and fallback unchanged.
native_map_prepare:
    pushf
    M24_SAVE_ALL
    push ds
    push es
    mov byte [cs:map_batch_ready],0
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .done
    cmp byte [0F23h],0
    jg .done
    cmp word [cs:tile_ready],1
    jne .done
    cmp [05980h],ax
    jne .done
    cmp [05982h],ax
    jne .done
    cmp [05988h],ax
    jne .done
    cmp [0598Ah],ax
    jne .done
    cmp [0598Ch],ax
    jne .done
    mov ax,[cs:clip_seg]
    cmp [05984h],ax
    jne .done
    cmp word [0CD16h],native_tile
    jne .done
    mov ax,cs
    cmp [0CD18h],ax
    jne .done
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz .done
    cmp word [2B52h],16
    jne .done
    cmp word [2B54h],16
    jne .done
    mov bx,[29C4h]
    cmp bx,1
    jl .done
    cmp bx,40
    ja .done
    cmp di,bx
    jne .done
    mov cx,[29C2h]
    cmp cx,1
    jl .done
    cmp cx,24
    ja .done
    shl bx,1
    shl bx,1
    shl bx,1
    shl bx,1
    shl cx,1
    shl cx,1
    shl cx,1
    shl cx,1
    mov ax,[29E8h]
    cmp ax,624
    ja .done
    test ax,7
    jnz .done
    add bx,ax
    cmp bx,640
    ja .done
    dec bx
    mov dx,[29E6h]
    cmp dx,EGC_LOGICAL_HEIGHT-16
    ja .done
    add cx,dx
    cmp cx,EGC_LOGICAL_HEIGHT
    ja .done
    dec cx
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    je .accepted
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov di,64
.clip:
    cmp si,0FFF8h
    ja .done
    cmp word [es:si],0FFFFh
    je .done
    push ax
    mov ax,[es:si]
    cmp ax,[es:si+4]
    pop ax
    jg .done
    push ax
    mov ax,[es:si+2]
    cmp ax,[es:si+6]
    pop ax
    jg .done
    cmp dx,[es:si]
    jl .next
    cmp ax,[es:si+2]
    jl .next
    cmp cx,[es:si+4]
    jg .next
    cmp bx,[es:si+6]
    jle .accepted
.next:
    add si,8
    jc .done
    dec di
    jnz .clip
    jmp .done
.accepted:
    mov byte [cs:map_batch_ready],1
.done:
    pop es
    pop ds
    M24_RESTORE_ALL
    popf
    mov [ss:bp-0Eh],di
    mov es,[05988h]
    retf

native_map_finish:
    mov byte [cs:map_batch_ready],0
    mov ax,[ss:bp-1Eh]
    mov dx,[ss:bp-1Ch]
    retf
