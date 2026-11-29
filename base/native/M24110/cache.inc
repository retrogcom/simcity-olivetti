 ; Immutable shared32-byte bank-ordered tile fragments. All ownership is through
 ; the original far allocator. tile_index contains tile-major four segment words;
 ; each fragment starts at offset0 in its paragraph-aligned segment.
 ; Near native_cache_load: DS=game, import pointers initialized. PreservesBP/DS,
 ; clearsDF; CF0 means all960tiles ready, CF1 means complete ownership cleanup.
 ; Reinitialization deliberately releases the old cache before reading the stream.

native_cache_load:
    push bp
    push ds
    mov ds,[cs:game_ds]
    cld
    call native_release
    mov byte [cs:failure_stage],'H'
    mov ax,16400
    call native_cache_malloc
    mov bx,ax
    or bx,dx
    jz .failed
    mov [cs:cache_hash_raw_ptr],ax
    mov [cs:cache_hash_raw_ptr+2],dx
    mov bx,16384
    call native_cache_normalize
    jc .failed
    mov [cs:cache_hash_segment],dx
    mov es,dx
    xor di,di
    xor ax,ax
    mov cx,8192
    rep stosw
    mov byte [cs:failure_stage],'T'
    test byte [1454h],0FFh
    jnz .tiles
    mov ax,65
    call native_read_tile_bytes
    cmp ax,65
    jne .failed
    mov ax,[cs:tile_input+3]
    mov [29A2h],ax
.tiles:
    mov word [cs:load_tile],0
.tile:
    mov ax,128
    call native_read_tile_bytes
    cmp ax,128
    jne .failed
    mov word [cs:load_plane],0
.plane:
    mov bx,[cs:load_plane]
    mov dx,6
    sub dx,bx                     ; I/R/G/B stream -> physicalB/G/R/I planes
    xor bx,bx
    mov di,cache_piece
    mov bp,0A53Ch
.group:
    mov si,bx
    shl si,1
    shl si,1
    shl si,1
    add si,dx
%assign CACHE_ROW 0
%rep 4
    mov ax,[cs:tile_input+si+CACHE_ROW*32]
    mov [cs:di],ax
    add di,2
    push cx
    mov cl,5
    rol bp,cl
    pop cx
    xor bp,ax
    add bp,09E37h
%assign CACHE_ROW CACHE_ROW+1
%endrep
    inc bx
    cmp bx,4
    jb .group
.piece_ready:
    and bp,8191
    shl bp,1
    mov es,[cs:cache_hash_segment]
    mov cx,8192
.hash_probe:
    mov dx,[es:bp]
    test dx,dx
    jz .new_piece
    push ds
    push es
    push cx
    mov ds,dx
    push cs
    pop es
    xor si,si
    mov di,cache_piece
    mov cx,16
    repe cmpsw
    pop cx
    pop es
    pop ds
    je .found
    add bp,2
    and bp,03FFEh
    loop .hash_probe
    jmp .failed                   ; corruption/full table is bounded, never spins
.new_piece:
    cmp word [cs:cache_unique_count],3840
    jae .failed
    cmp word [cs:cache_page_count],0
    je .new_page
    cmp word [cs:cache_page_used],64
    jb .page_ready
.new_page:
    cmp word [cs:cache_page_count],60
    jae .failed
    mov ax,2064
    call native_cache_malloc
    mov bx,ax
    or bx,dx
    jz .failed
    mov bx,[cs:cache_page_count]
    shl bx,1
    shl bx,1
    mov [cs:cache_page_raw_ptrs+bx],ax
    mov [cs:cache_page_raw_ptrs+bx+2],dx
    inc word [cs:cache_page_count]  ; ownership recorded before normalization
    mov bx,2048
    call native_cache_normalize
    jc .failed
    mov bx,[cs:cache_page_count]
    dec bx
    shl bx,1
    mov [cs:cache_page_segments+bx],dx
    mov word [cs:cache_page_bytes+bx],2048
    mov word [cs:cache_page_used],0
.page_ready:
    mov bx,[cs:cache_page_count]
    dec bx
    shl bx,1
    mov dx,[cs:cache_page_segments+bx]
    mov ax,[cs:cache_page_used]
    shl ax,1
    add dx,ax                     ;32bytes = two paragraphs per unique fragment
    push ds
    push es
    mov es,dx
    push cs
    pop ds
    mov si,cache_piece
    xor di,di
    mov cx,16
    rep movsw
    pop es
    pop ds
    mov es,[cs:cache_hash_segment]
    mov [es:bp],dx
    inc word [cs:cache_page_used]
    inc word [cs:cache_unique_count]
.found:
    mov bx,[cs:load_tile]
    shl bx,1
    shl bx,1
    shl bx,1
    add bx,[cs:load_plane]
    mov [cs:tile_index+bx],dx
    add word [cs:load_plane],2
    cmp word [cs:load_plane],8
    jb .plane
    inc word [cs:load_tile]
    cmp word [cs:load_tile],960
    jb .tile
.loaded:
    call native_cache_free_hash
    call native_cache_compact_last
    mov word [cs:tile_ready],1
    pop ds
    pop bp
    cld
    clc
    ret
.failed:
    call native_release
    pop ds
    pop bp
    cld
    stc
    ret

 ; AX=size -> original raw DX:AX. PreserveBP (hash slot) and callerDS.
native_cache_malloc:
    push bp
    push ds
    push ax
    call far [cs:malloc_ptr]
    add sp,2
    pop ds
    pop bp
    cld
    ret

 ; RawDX:AX plus BX=payloadbytes -> DX=aligned segment, CF0. All payloads
 ; are paragraph multiples. Reject arithmetic wrap and any non-conventional span.
native_cache_normalize:
    mov cx,ax
    and cx,15
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add dx,ax
    jc .bad
    test cx,cx
    jz .aligned
    inc dx
    jz .bad
.aligned:
    test dx,dx
    jz .bad
    mov ax,bx
    add ax,15
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add ax,dx
    jc .bad
    cmp ax,0A000h
    ja .bad
    clc
    ret
.bad:
    stc
    ret

 ; RawDX:AX owned block. Original free takes a far pointer, caller cleanup.
native_cache_free_raw:
    push ds
    push dx
    push ax
    call far [cs:free_ptr]
    add sp,4
    pop ds
    cld
    ret

native_cache_free_hash:
    M24_SAVE_ALL
    push ds
    mov ds,[cs:game_ds]
    mov ax,[cs:cache_hash_raw_ptr]
    mov dx,[cs:cache_hash_raw_ptr+2]
    mov bx,ax
    or bx,dx
    jz .empty
    call native_cache_free_raw
.empty:
    mov word [cs:cache_hash_raw_ptr],0
    mov word [cs:cache_hash_raw_ptr+2],0
    mov word [cs:cache_hash_segment],0
    pop ds
    M24_RESTORE_ALL
    cld
    ret

 ; Optional last-page compaction. No ready tile can observe pointer changes.
 ; Failure to allocate/normalize the replacement leaves the valid full page.
native_cache_compact_last:
    M24_SAVE_ALL
    push ds
    push es
    mov ax,[cs:cache_page_used]
    test ax,ax
    jz .done
    cmp ax,64
    jae .done
    push cx
    mov cl,5
    shl ax,cl
    pop cx
    mov [cs:cache_compact_bytes],ax
    add ax,16
    call native_cache_malloc
    mov bx,ax
    or bx,dx
    jz .done
    mov [cs:cache_replacement_raw_ptr],ax
    mov [cs:cache_replacement_raw_ptr+2],dx
    mov bx,[cs:cache_compact_bytes]
    call native_cache_normalize
    jc .abandon
    mov [cs:cache_compact_new_segment],dx
    mov bx,[cs:cache_page_count]
    dec bx
    shl bx,1
    mov ax,[cs:cache_page_segments+bx]
    mov [cs:cache_compact_old_segment],ax
    mov ds,ax
    mov es,dx
    xor si,si
    xor di,di
    mov cx,[cs:cache_compact_bytes]
    shr cx,1
.copy:
    rep movsw
    mov ds,[cs:game_ds]
    mov dx,[cs:cache_compact_old_segment]
    mov di,[cs:cache_compact_bytes]
    shr di,1
    shr di,1
    shr di,1
    shr di,1
    add di,dx                     ; old live segment range, exclusive upper bound
    mov si,[cs:cache_compact_new_segment]
    sub si,dx
    xor bx,bx
    mov cx,3840
.reindex:
    mov ax,[cs:tile_index+bx]
    cmp ax,dx
    jb .next_index
    cmp ax,di
    jae .next_index
    add ax,si
    mov [cs:tile_index+bx],ax
.next_index:
    add bx,2
    loop .reindex
    mov si,[cs:cache_page_count]
    dec si
    shl si,1
    shl si,1
    mov ax,[cs:cache_page_raw_ptrs+si]
    mov dx,[cs:cache_page_raw_ptrs+si+2]
    push si
    call native_cache_free_raw
    pop si
    mov ax,[cs:cache_replacement_raw_ptr]
    mov dx,[cs:cache_replacement_raw_ptr+2]
    mov [cs:cache_page_raw_ptrs+si],ax
    mov [cs:cache_page_raw_ptrs+si+2],dx
    shr si,1
    mov ax,[cs:cache_compact_new_segment]
    mov [cs:cache_page_segments+si],ax
    mov ax,[cs:cache_compact_bytes]
    mov [cs:cache_page_bytes+si],ax
    jmp .clear_replacement
.abandon:
    mov ax,[cs:cache_replacement_raw_ptr]
    mov dx,[cs:cache_replacement_raw_ptr+2]
    call native_cache_free_raw
.clear_replacement:
    mov word [cs:cache_replacement_raw_ptr],0
    mov word [cs:cache_replacement_raw_ptr+2],0
.done:
    pop es
    pop ds
    M24_RESTORE_ALL
    cld
    ret

 ; Idempotent cleanup includes partial initialization and optional replacement.
 ; Preserve allGPRs/DS/ES, clearDF. Clear readiness before freeing any source.
native_release:
    M24_SAVE_ALL
    push ds
    push es
    cld
    mov word [cs:tile_ready],0
    mov ds,[cs:game_ds]
    call native_cache_free_hash
    mov ax,[cs:cache_replacement_raw_ptr]
    mov dx,[cs:cache_replacement_raw_ptr+2]
    mov bx,ax
    or bx,dx
    jz .pages
    call native_cache_free_raw
.pages:
    mov word [cs:cache_replacement_raw_ptr],0
    mov word [cs:cache_replacement_raw_ptr+2],0
    xor si,si
.next:
    mov ax,[cs:cache_page_raw_ptrs+si]
    mov dx,[cs:cache_page_raw_ptrs+si+2]
    mov bx,ax
    or bx,dx
    jz .skip
    push si
    call native_cache_free_raw
    pop si
.skip:
    mov word [cs:cache_page_raw_ptrs+si],0
    mov word [cs:cache_page_raw_ptrs+si+2],0
    add si,4
    cmp si,240
    jb .next
    push cs
    pop es
    xor ax,ax
    mov di,cache_page_segments
    mov cx,120                    ; adjacent60segment+60capacity words
    rep stosw
    mov di,tile_index
    mov cx,3840
    rep stosw
    mov [cs:cache_page_count],ax
    mov [cs:cache_page_used],ax
    mov [cs:cache_unique_count],ax
    pop es
    pop ds
    M24_RESTORE_ALL
    cld
    ret
