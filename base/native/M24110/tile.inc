 ; Native SimCity tile-ID callback, parameterized logical height, fixed640-pixel width.
 ; FAR cdecl (id,x,y): caller removes6 bytes. IDs0..955 match original CD16.
 ; Preserve allGPRs,DS,ES; leaveDFclear. No port or interrupt access.
 ; Ready=0/invalidID silently returns like original invalid-ID guard.
 ; Fastpath: whole visible byte-aligned tile, zero trims, and either no clip
 ; list or full containment in one allowed rectangle. Valid terminated partial
 ; unions copy directly from the cache; unknown/unaligned/offscreen/trimmed cases
 ; retain the original region wrapper. Excluded tiles are culled without unpack.

native_tile:
    push bp
    mov bp,sp
    M24_SAVE_ALL
    push ds
    push es
    cld
    call cursor_touch_public_tile
    cmp word [cs:tile_ready],1
    jne .done
    cmp word [ss:bp+6],955
    ja .done
    mov ax,[cs:clip_seg]
    mov es,ax
    cmp word [es:0C3Ah],0
    jne .clip_active
    cmp word [012Ah],0
    jne .fallback
    cmp word [012Ch],0
    jne .fallback
    mov ax,[ss:bp+8]
    cmp ax,624
    ja .fallback
    test ax,7
    jnz .fallback
    mov dx,[ss:bp+10]
    cmp dx,EGC_LOGICAL_HEIGHT-16
    ja .fallback
.copy:
    mov bx,[ss:bp+6]
    shl bx,1
    shl bx,1
    shl bx,1
    shr ax,1
    shr ax,1
    shr ax,1
    mov si,dx
    shl si,1
     ; Keep four bank destinations in registers. PUSHA saved the frame BP;
     ; POPA restores it before the shared MOV SP,BP epilogue. No fallback
     ; branches or argument reads remain after BP is reused here.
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
     ; Same whole-tile qualification as the no-list fastpath. The retained
     ; original wrappers use signed inclusive allowed rectangles (a union).
    cmp word [012Ah],0
    jne .fallback
    cmp word [012Ch],0
    jne .fallback
    mov ax,[ss:bp+8]
    cmp ax,624
    ja .fallback
    test ax,7
    jnz .fallback
    mov dx,[ss:bp+10]
    cmp dx,EGC_LOGICAL_HEIGHT-16
    ja .fallback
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
    push ax
    mov ax,[es:si]
    cmp ax,[es:si+4]
    pop ax
    jg .fallback
    push ax
    mov ax,[es:si+2]
    cmp ax,[es:si+6]
    pop ax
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
    jnz native_tile_partial       ; bounded direct opaque intersections
.culled:
    jmp .done                     ; original opaque draw would affect no pixels

.fallback:
     ; Reconstruct canonical I/R/G/B row-interleaved image in private128B.
     ; Shared source fragments are bank-ordered; map slot s -> row(s%4)*4+s/4.
    push cs
    pop es
    mov bx,[ss:bp+6]
    shl bx,1
    shl bx,1
    shl bx,1
%assign TI_PLANE 0
%rep 4
    mov ds,[cs:tile_index+bx+TI_PLANE*2]
    xor si,si
%assign TI_SLOT 0
%rep 16
    lodsw
    mov [es:tile_fallback_buffer+((TI_SLOT % 4)*4+(TI_SLOT / 4))*8+(3-TI_PLANE)*2],ax
%assign TI_SLOT TI_SLOT+1
%endrep
%assign TI_PLANE TI_PLANE+1
%endrep
    mov ds,[cs:game_ds]
     ; Original EGA tile copies are opaque; preserve caller ROP around wrapper.
    xor ax,ax
    mov al,[011Bh]
    push ax
    mov byte [011Bh],0
    push word [cs:m24_literal_1]
    push word [cs:m24_literal_1]
    push cs
    push word [cs:m24_literal_8]
    push word [ss:bp+10]
    push word [ss:bp+8]
    call far [0CD1Ah]
    add sp,12
    pop ax
    mov [011Bh],al
.done:
    pop es
    pop ds
    M24_RESTORE_ALL
    mov sp,bp
    pop bp
    cld
    retf
%include "tileclip.inc"
tile_code_end:

