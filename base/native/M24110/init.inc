 ; Original E1.12 high-resolution init replacement. FAR cdecl, one ignoredword.
 ; Caller DS is game DGROUP; successAX1. Failure releases owned cache then exits
 ; explicitly in text mode, avoiding partly-installed graphics or stale pointers.
 ; Reclaimed original CGA entries must terminate before any font bytes execute.
 ; This also works before native_init: owned cache pointers are initially zero.
native_unsupported_cga:
    mov [cs:game_ds],ds
    mov byte [cs:failure_stage],'C'
    jmp native_fail

native_init:
    push bp
    mov bp,sp
    M24_SAVE_ALL
    push ds
    push es
    cld
    mov [cs:game_ds],ds
    mov byte [cs:failure_stage],'R'
    mov ax,cs
    sub ax,0431Eh
    mov [cs:graphics_seg],ax
    mov ax,cs
    sub ax,1EFDh
    mov [cs:clip_seg],ax
    mov ax,cs
    sub ax,23C1h
    mov [cs:malloc_ptr+2],ax
    mov [cs:free_ptr+2],ax
    mov ax,cs
    sub ax,03E59h
    mov [cs:stream_ptr+2],ax
     ; Original RAM callback table, retaining region wrappers. Native tileID
     ; bypasses the EGA VRAM cache adapter while ordinary RAM images still work.
    les si,[09ECh]
    mov di,0CCE6h
    mov cx,52
.callbacks:
    mov ax,[es:si]
    mov [di],ax
    add si,2
    add di,2
    loop .callbacks
    mov word [0CD16h],native_tile
    mov [0CD18h],cs
    mov [00F2h],ds
    mov word [00F4h],0A000h
    mov word [00F6h],EGC_SCREEN_WIDTH
    mov word [00F8h],EGC_LOGICAL_HEIGHT
    mov word [00FAh],80
     ; Original helper-facing linear table supports up to 480 rows.
     ; Fill the logical game rows; EGC addresses use the separate banked table.
    xor ax,ax
    mov di,013Ch
    mov cx,EGC_LOGICAL_HEIGHT
.linear:
    mov [di],ax
    add ax,80
    add di,2
    loop .linear
    xor bx,bx
.rows:
    mov ax,bx
    shr ax,1
    mov dx,ax
    and dx,3
    push cx
    mov cl,13
    shl dx,cl
    pop cx
    shr ax,1
    shr ax,1
    mov cx,80
    push dx
    mul cx
    pop dx
    add ax,dx
    mov [cs:egc_rows+bx],ax
    add bx,2
    cmp bx,EGC_PHYSICAL_HEIGHT*2
    jb .rows
     ; Set a usable font before any error or later caller font selection.
     ; Reuse the FAR setter so relocated and standalone font pointers agree.
    push cs
    call egc_font14
     ; Require the original named character resident, not an ordinary file.
    push ds
    push cs
    pop ds
    mov dx,resident_name
    mov ax,3D00h
    int 21h
    pop ds
    jc native_fail
    mov bx,ax
    mov [cs:resident_handle],ax
    mov ax,4400h
    int 21h
    jc .resident_bad
    test dx,0080h
    jz .resident_bad
    mov ah,3Eh
    int 21h
    jc native_fail
     ; The cache owns all page/hash lifetimes and releases any previous cache.
.cache_ready:
    call native_cache_load
    jc native_fail
    mov byte [cs:failure_stage],'V'
    mov ax,0042h
    call native_bios10
    call native_query_mode
    cmp al,42h
    jne native_fail
    cld
     ; Explicitly clear all four complete apertures, including bankpadding.
    mov bx,0A000h
.clear_plane:
    mov es,bx
    xor di,di
    xor ax,ax
    mov cx,16384
    rep stosw
    add bx,0800h
    cmp bx,0B800h
    jbe .clear_plane
    push cs
    call native_palette
     ; Resident query must return native42 and a bounded full palette record.
    call native_query_mode
    cmp al,42h
    jne native_fail
    mov ax,es
    test ax,ax
    jz native_fail
    cmp di,0FEFFh
    ja native_fail
    mov bx,di
    add bx,256
    shr bx,1
    shr bx,1
    shr bx,1
    shr bx,1
    add ax,bx
    jc native_fail
    cmp ax,0A000h
    jae native_fail
    mov si,palette_record
    mov cx,257
.verify_palette:
    mov al,[cs:si]
    cmp al,[es:di]
    jne native_fail
    inc si
    inc di
    loop .verify_palette
     ; Expand the original default map and linked bottom controls once.
    call native_layout_init
    pop es
    pop ds
    M24_RESTORE_ALL
    pop bp
    mov ax,1
    cld
    retf
.resident_bad:
    mov bx,[cs:resident_handle]
    mov ah,3Eh
    int 21h
    jmp native_fail

 ; AX=count -> AX=bytes. Existing active PGF decoder state supplies input.
native_read_tile_bytes:
    push ds
    push ax
    push cs
    push word [cs:m24_literal_4]
    call far [cs:stream_ptr]
    add sp,6
    pop ds
    cld
    ret

 ; Replaces original EGA palette setter. Current DS0957 points to the17-byte
 ; EGA record; map first16six-bit entries to the documented RGBI approximation.
native_palette:
    mov byte [cs:failure_stage],'P'
    M24_SAVE_ALL
    push ds
    push es
    cld
    les si,[0957h]
    xor bx,bx
.next_colour:
    mov al,[es:si]
    xor ah,ah
    and ax,63
    mov di,ax
    mov al,[cs:ega_to_rgbi+di]
    mov [cs:palette_record+1+bx],al
    inc si
    inc bx
    cmp bx,16
    jb .next_colour
    push cs
    pop ds
    push cs
    pop es
    mov byte [palette_record],4
    mov si,palette_record+1
    mov di,palette_record+17
    mov cx,240
    rep movsb                     ; overlapping forwardcopy repeats16-entry map
    mov ax,0B05h
    xor bx,bx
    mov si,palette_record
    call native_bios10
     ; The final two physical lines are outside the game. Paint a black index there
     ; after palette changes, choosing any mapped physicalblack entry.
    xor bx,bx
.find_black:
    cmp byte [cs:palette_record+1+bx],0
    je .have_black
    inc bx
    cmp bx,16
    jb .find_black
     ; Original CEGA palette alwayscontainsblack. Fail visibly if that contract
     ; changes instead of assigning a nonblack border while claiming otherwise.
    jmp native_fail
.have_black:
    mov dx,bx                     ; DL=black gamecolour index
    mov bx,0A000h
    mov dh,1
.black_plane:
    mov es,bx
    xor ax,ax
    test dl,dh
    jz .black_value
    dec ax
.black_value:
    mov si,EGC_LOGICAL_HEIGHT*2    ; First row outside the logical game
.black_row:
    mov di,[cs:egc_rows+si]
    mov cx,40
    rep stosw
    add si,2
    cmp si,EGC_PHYSICAL_HEIGHT*2
    jb .black_row
    add bx,0800h
    shl dh,1
    cmp dh,16
    jb .black_plane
    pop es
    pop ds
    M24_RESTORE_ALL
    cld
    retf

 ; Same register/DF protection as physically qualified SCBENCH bios10.
 ; AX remains the service input/output; all other ordinary registers preserved.
native_bios10:
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    int 10h
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    cld
    ret

 ; Preserve caller context except documented query outputs AX,BX,ES,DI.
 ; The resident palette query's far pointer must survive for bounds/contentcheck.
native_query_mode:
    push cx
    push dx
    push si
    push bp
    push ds
    mov ax,0F00h
    int 10h
    pop ds
    pop bp
    pop si
    pop dx
    pop cx
    cld
    ret

native_fail:
    cld
    mov ax,3
    call native_bios10
    call native_release
    push cs
    pop ds
    mov dx,failure_message
    mov ah,09h
    int 21h
    mov ax,4C01h
    int 21h
    hlt                           ; DOStermination mustnotreturn
