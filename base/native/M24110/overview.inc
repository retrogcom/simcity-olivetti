 ; Bounded City Form overview scan, called inside original A21E frame.
 ; CF1: all12000 dirty-cache comparisons/draws completed; caller jumps A3C0.
 ; CF0: original BP[-12h/-10h] far-cache setup replayed; original loop resumes.
 ; Everything outside the cell loops remains original. No global scratch/cache.
 ; FAR noargs; preserve GPR,DS,ES; clearDF,preserveIF. Caller DS=SS required.
%define OV_WORLD -54
%define OV_Y -56
%define OV_X -58
%define OV_ROWS -60
%define OV_GROUPS -62
%define OV_MASK -64
%define OV_TILEBASE -66
%define OV_TILESEG -68
%define OV_X0 -70
%define OV_Y0 -72
%define OV_ROWSTART -74
%define OV_ONE -76
%define OV_PREFIX -78
%define OV_SUFFIX -80
%define OV_BATCHES -82
%define OV_DIRECT -84
%define OV_BUF -52

native_overview_draw:
    EGC_ENTER 84
    call cursor_flush
    mov ax,ds
    cmp ax,[cs:game_ds]
    jne .fallback
    mov dx,ss
    cmp ax,dx
    jne .fallback
    cmp word [2B4Ah],3
    jne .fallback
    cmp word [2B4Ch],3
    jne .fallback
    cmp word [2B4Eh],12
    jne .fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    or al,[011Bh]
    jnz .fallback
    cmp word [0CD42h],03D35h
    jne .fallback
    mov ax,[cs:graphics_seg]
    cmp [0CD44h],ax
    jne .fallback
    mov ax,[cs:clip_seg]
    cmp [0598Eh],ax
    jne .fallback
    mov es,ax
    mov ax,[cs:game_ds]
    cmp [05990h],ax
    jne .fallback
    mov ax,[2AE0h]
    cmp ax,280
    ja .fallback
    mov [ss:bp+OV_X0],ax
    mov ax,[2ADEh]
    cmp ax,EGC_LOGICAL_HEIGHT-300
    ja .fallback
    mov [ss:bp+OV_Y0],ax
    mov ax,[es:0EF40h]
    cmp ax,0D300h             ; 960records x12B must fit without source wrap
    ja .fallback
    mov [ss:bp+OV_TILEBASE],ax
    mov ax,[es:0EF42h]
    mov [ss:bp+OV_TILESEG],ax
     ; An explicitly empty clip list has no pixel work to batch. Retain the
     ; original cheap scan rather than composing invisible source strips.
    mov word [ss:bp+OV_DIRECT],0
    cmp word [es:0C3Ah],0
    jne .clip_active
    inc word [ss:bp+OV_DIRECT]
    jmp .clip_has_work
.clip_active:
    les bx,[es:0C38h]
    cmp word [es:bx],0FFFFh
    je .fallback
.clip_has_work:
     ; Reject unsupported IDs before touching any dirty cache or video bytes.
    mov si,611Ch
    mov cx,1500
.validate:
%rep 8
    lodsw
    and ax,03FFh
    cmp ax,960
    jae .fallback
%endrep
    loop .validate
     ; Align24pixel strips with at most7 ordinary prefix cells and7 tailcells.
    mov ax,[ss:bp+OV_X0]
    and ax,7
    M24_TIMES_3
    neg ax
    and ax,7
    mov [ss:bp+OV_PREFIX],ax
    mov dx,8
    sub dx,ax
    mov cx,14
    or ax,ax
    jnz .unaligned_origin
    xor dx,dx
    inc cx
.unaligned_origin:
    mov [ss:bp+OV_SUFFIX],dx
    mov [ss:bp+OV_BATCHES],cx
    mov word [ss:bp+OV_ROWSTART],611Ch
    mov word [ss:bp+OV_ROWS],100
    mov ax,[ss:bp+OV_Y0]
    mov [ss:bp+OV_Y],ax
.row:
    mov ax,[ss:bp+OV_ROWSTART]
    mov [ss:bp+OV_WORLD],ax
    mov ax,[ss:bp+OV_X0]
    mov [ss:bp+OV_X],ax
    mov ax,[ss:bp+OV_BATCHES]
    mov [ss:bp+OV_GROUPS],ax
    mov cx,[ss:bp+OV_PREFIX]
    call .edges
.group:
     ; DS is game_ds on every edge/mixed/direct return. Index the matching
     ; dirty cache through the fixed world-to-cache displacement directly.
    mov es,[cs:clip_seg]
    mov si,[ss:bp+OV_WORLD]
    xor dx,dx
%assign OV_I 0
%rep 8
    mov ax,[si+OV_I*200]
    and ax,03FFh
    cmp [es:si+2CEEh+OV_I*200],ax
    je .same %+ OV_I
     ; Only dirty IDs are consumed by all_dirty or the corresponding mixed
     ; bit. Clean cells need no temporary store; no extra validation pass.
    mov [ss:bp-2-OV_I*2],ax
    or dl,1<<OV_I
.same %+ OV_I:
%assign OV_I OV_I+1
%endrep
    or dl,dl
    jz .next_group
    mov [ss:bp+OV_MASK],dx
    cmp dl,0FFh
    jne .mixed
.all_dirty:
     ; Keep dirty-cache update semantics. Save8 bounded source-record offsets.
%assign OV_I 0
%rep 8
    mov ax,[ss:bp-2-OV_I*2]
    mov [es:si+2CEEh+OV_I*200],ax
    M24_TIMES_12
    add ax,[ss:bp+OV_TILEBASE]
    mov [ss:bp-2-OV_I*2],ax
%assign OV_I OV_I+1
%endrep
    mov ds,[ss:bp+OV_TILESEG]
     ; Three output phases retain the eight source pointers in registers.
     ; Each source byte is read once. Boundary-cell bits are merged in the
     ; existing stack-local strip, with no persistent source or clip cache.
    mov bx,[ss:bp-2]
    mov si,[ss:bp-4]
    mov di,[ss:bp-6]
%assign OV_PAIR 0
%rep 6
    mov ax,[bx+OV_PAIR*2]
    and ax,0E0E0h
    mov dx,[si+OV_PAIR*2]
    shr dx,1
    shr dx,1
    shr dx,1
    and dx,1C1Ch
    or ax,dx
    mov cx,[di+OV_PAIR*2]
    rol cx,1
    rol cx,1
    mov dx,cx
    xchg dl,dh
    and dx,0303h
    or ax,dx
    mov [ss:bp+OV_BUF+OV_PAIR*6],al
    mov [ss:bp+OV_BUF+OV_PAIR*6+3],ah
    and cx,8080h
    mov [ss:bp+OV_BUF+OV_PAIR*6+1],cl
    mov [ss:bp+OV_BUF+OV_PAIR*6+4],ch
%assign OV_PAIR OV_PAIR+1
%endrep
.pack_mid:
    mov bx,[ss:bp-8]
    mov si,[ss:bp-10]
    mov di,[ss:bp-12]
%assign OV_PAIR 0
%rep 6
    mov ax,[bx+OV_PAIR*2]
    shr ax,1
    and ax,7070h
    mov dx,[si+OV_PAIR*2]
    shr dx,1
    shr dx,1
    shr dx,1
    shr dx,1
    and dx,0E0Eh
    or ax,dx
    mov cx,[di+OV_PAIR*2]
    rol cx,1
    mov dx,cx
    xchg dl,dh
    and dx,0101h
    or ax,dx
    or [ss:bp+OV_BUF+OV_PAIR*6+1],al
    or [ss:bp+OV_BUF+OV_PAIR*6+4],ah
    and cx,0C0C0h
    mov [ss:bp+OV_BUF+OV_PAIR*6+2],cl
    mov [ss:bp+OV_BUF+OV_PAIR*6+5],ch
%assign OV_PAIR OV_PAIR+1
%endrep
    mov bx,[ss:bp-14]
    mov si,[ss:bp-16]
%assign OV_PAIR 0
%rep 6
    mov ax,[bx+OV_PAIR*2]
    shr ax,1
    shr ax,1
    and ax,3838h
    mov dx,[si+OV_PAIR*2]
    push cx
    mov cl,5
    shr dx,cl
    pop cx
    and dx,0707h
    or ax,dx
    or [ss:bp+OV_BUF+OV_PAIR*6+2],al
    or [ss:bp+OV_BUF+OV_PAIR*6+5],ah
%assign OV_PAIR OV_PAIR+1
%endrep
    cmp word [ss:bp+OV_DIRECT],0
    jne .direct_copy
    mov ds,[cs:game_ds]
    push word [cs:m24_literal_7]
    push word [cs:m24_literal_2]
    push ss
    lea ax,[bp+OV_BUF]
    push ax
    push word [ss:bp+OV_Y]
    push word [ss:bp+OV_X]
    call far [0CD42h]
    add sp,12
    jmp .next_group
 ; Null clipping was checked at entry. The original caller coordinates cursor
 ; visibility; cursor IRQ clip-pointer swaps restore that pointer before return.
 ; Only complete dirty, byte-aligned24x3 strips use this local direct upload.
.direct_copy:
    mov cx,[ss:bp+OV_X]
    shr cx,1
    shr cx,1
    shr cx,1
    mov bx,[ss:bp+OV_Y]
    shl bx,1
    mov ax,[cs:egc_rows+bx]
    add ax,cx
    mov dx,[cs:egc_rows+bx+2]
    add dx,cx
    mov bx,[cs:egc_rows+bx+4]
    add bx,cx
    push ss
    pop ds
    test cx,1
    jnz .direct_odd
%macro OV_COPY_STRIP 1
%assign OV_PLANE 0
%rep 4
    mov es,[cs:egc_reverse_planes+OV_PLANE*2]
    lea si,[bp+OV_BUF+OV_PLANE*3]
    mov di,ax
%if %1
    movsb
    movsw
%else
    movsw
    movsb
%endif
    add si,9
    mov di,dx
%if %1
    movsb
    movsw
%else
    movsw
    movsb
%endif
    add si,9
    mov di,bx
%if %1
    movsb
    movsw
%else
    movsw
    movsb
%endif
%assign OV_PLANE OV_PLANE+1
%endrep
%endmacro
    OV_COPY_STRIP 0
    jmp .direct_done
.direct_odd:
    OV_COPY_STRIP 1
.direct_done:
    mov ds,[cs:game_ds]
    jmp .next_group
.mixed:
     ; Constant-index sparse dispatch avoids an8-iteration bookkeeping loop.
%assign OV_I 0
%rep 8
    test word [ss:bp+OV_MASK],1<<OV_I
    jz .skip_cell %+ OV_I
    mov ax,[ss:bp-2-OV_I*2]
    mov di,[ss:bp+OV_WORLD]
    mov es,[cs:clip_seg]
    mov [es:di+2CEEh+OV_I*200],ax
    M24_TIMES_12
    add ax,[ss:bp+OV_TILEBASE]
    push word [cs:m24_literal_7]
    push word [cs:m24_literal_7]
    push word [ss:bp+OV_TILESEG]
    push ax
    push word [ss:bp+OV_Y]
    mov ax,[ss:bp+OV_X]
%if OV_I
    add ax,OV_I*3
%endif
    push ax
    call far [0CD42h]
    add sp,12
.skip_cell %+ OV_I:
%assign OV_I OV_I+1
%endrep
.next_group:
    add word [ss:bp+OV_WORLD],1600
    add word [ss:bp+OV_X],24
    dec word [ss:bp+OV_GROUPS]
    jnz .group
    mov cx,[ss:bp+OV_SUFFIX]
    call .edges
    add word [ss:bp+OV_ROWSTART],2
    add word [ss:bp+OV_Y],3
    dec word [ss:bp+OV_ROWS]
    jnz .row
    stc
    EGC_EXIT
.edges:
    mov [ss:bp+OV_ONE],cx
    or cx,cx
    jz .edges_done
.edge_cell:
    mov si,[ss:bp+OV_WORLD]
    mov ax,[si]
    and ax,03FFh
    mov di,si
    add di,2CEEh
    mov es,[cs:clip_seg]
    cmp [es:di],ax
    je .edge_next
    mov [es:di],ax
    M24_TIMES_12
    add ax,[ss:bp+OV_TILEBASE]
    push word [cs:m24_literal_7]
    push word [cs:m24_literal_7]
    push word [ss:bp+OV_TILESEG]
    push ax
    push word [ss:bp+OV_Y]
    push word [ss:bp+OV_X]
    call far [0CD42h]
    add sp,12
.edge_next:
    add word [ss:bp+OV_WORLD],200
    add word [ss:bp+OV_X],3
    dec word [ss:bp+OV_ONE]
    jnz .edge_cell
.edges_done:
    ret
.fallback:
    mov bx,[ss:bp]           ; original A21E parent BP
    mov word [ss:bx-12h],8E08h
    mov ax,[cs:clip_seg]
    mov [ss:bx-10h],ax
    clc
    EGC_EXIT
