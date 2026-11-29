; Private original main-map tile dispatch. FAR no stack arguments.
; SI=resolved tile ID, AX=x, DX=y, DS=game DGROUP; original parent BP live.
; Preserve SI, parent BP, DS and balanced SS:SP. Clear DF; preserve IF.
; AX/BX/CX/DX/DI/ES are dead at original A162 and are scratch here.
; Public native_tile remains unchanged. Unknown/custom cases use currentCD16.
native_map_tile:
    cmp byte [cs:map_batch_ready],2
    jne .general
    cmp si,959
    ja .general
    ; Qualified whole-map batch: no sprite composition or cursor intersection.
    ; SI remains the resolved ID for the original caller's cache update.
    push si
    push ds
    cld
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    add si,[00FCh]
    mov ds,[00FEh]
    call tile_upload
    pop ds
    pop si
    retf
.general:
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
    cmp byte [cs:map_batch_ready],0
    jne .certified
    cmp word [0CD16h],native_tile
    jne .fallback
    mov bx,cs
    cmp [0CD18h],bx
    jne .fallback
    cmp si,959
    ja .fallback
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
    cmp si,959
    ja .fallback
.copy:
    cmp byte [cs:animation_phase],2
    jne .ordinary_copy
    call animation_try_tile
    jc .done
.ordinary_copy:
    mov bx,sp
    mov si,[ss:bx+2]
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    shl si,1
    add si,[00FCh]
    mov ds,[00FEh]
    call tile_upload
    jmp .done

.clip_active:
    mov si,[es:0C38h]
    mov es,[es:0C3Ah]
    mov bx,ax
    add bx,15                    ; tile right inclusive
    mov di,dx
    add di,15                    ; tile bottom inclusive
    mov cx,64                    ; CL bounded records, CH any intersection
.clip_scan:
    cmp si,0FFFEh
    ja .fallback                 ; even the sentinel word would wrap
    cmp word [es:si],0FFFFh
    je .clip_end
    cmp si,0FFF8h
    ja .fallback                 ; complete rectangle must fit this segment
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
    jmp .copy                    ; one allowed rectangle covers every tilepixel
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
    jc .fallback                 ; unexamined data after offset wrap is unknown
    dec cl
    jnz .clip_scan
    jmp .fallback                ; bound reached without a terminal decision
.clip_end:
    test ch,ch
    jnz .partial       ; reuse the validated public partial engine
.culled:
    jmp .done                    ; original opaque draw would affect no pixels

.partial:
    jmp .fallback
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
    pusha
    push ds
    push es
    mov byte [cs:map_batch_ready],0
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .done
    cmp byte [0F23h],0
    jg .done
    cmp [5976h],ax
    jne .done
    cmp [5978h],ax
    jne .done
    cmp [597Eh],ax
    jne .done
    cmp [5980h],ax
    jne .done
    cmp [5982h],ax
    jne .done
    mov ax,[cs:clip_seg]
    cmp [597Ah],ax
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
    call mono_clip_covers
    jnc .done
.accepted:
    mov byte [cs:map_batch_ready],1
    cmp byte [cs:animation_phase],2
    je .done
    cmp byte [cs:cursor_pending],0
    je .plain_batch
    cmp ax,[cs:cursor_right]
    jg .plain_batch
    cmp dx,[cs:cursor_bottom]
    jg .plain_batch
    cmp bx,[cs:cursor_left]
    jl .plain_batch
    cmp cx,[cs:cursor_top]
    jge .done
.plain_batch:
    mov byte [cs:map_batch_ready],2
.done:
    pop es
    pop ds
    popa
    popf
    mov [ss:bp-0Eh],di
    mov es,[597Eh]
    retf

native_map_finish:
    mov byte [cs:map_batch_ready],0
    mov ax,[ss:bp-1Eh]
    mov dx,[ss:bp-1Ch]
    retf
