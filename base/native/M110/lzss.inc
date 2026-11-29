 ; Bounded chunk for original LZSS match loop raw565B..567C.
 ; FAR entry retains original decoder BP. AX flags and compressed SI survive.
 ; BX/CX ring indices, DX last byte, DI output and three counters advance.
 ; Return ZF = output exhausted; original567D performs the final match decrement.
 ; IF/DF unchanged. Short/rejected matches retain per-byte counter updates.
 ; The deliberately aliased parent output counter uses one exact reference byte.
 ; Forward source READ -> output WRITE -> ring WRITE is preserved byte by byte.
native_lzss_match:
    cmp bp,0A80h
    jb .low_parent
.normal_parent:
    cmp word [ss:0A72h],11
    jb .reference
    cmp word [ss:bp+0Ah],12
    jb .reference
    push bp
    mov bp,sp
    sub sp,12
    mov [ss:bp-2],ax
    mov [ss:bp-4],si
    mov [ss:bp-6],dx
    mov [ss:bp-8],cx
    mov [ss:bp-10],bx
    pushf
    pop ax
    test ax,0400h
    jnz .fallback
    mov ax,ss
    cmp ax,[cs:game_ds]
    jne .fallback
    mov ax,ds
    cmp ax,[cs:clip_seg]
    jne .fallback
    cmp bx,0FFFh
    ja .fallback
    cmp cx,0FFFh
    ja .fallback
    mov ax,[ss:0A72h]
    inc ax
    jz .fallback
    cmp ax,18
    ja .fallback
    mov si,[ss:bp]
    cmp si,2
    jb .fallback
    cmp si,0FFF3h
    ja .fallback
    cmp si,sp
    jb .fallback
    cmp word [ss:si+0Ah],0
    je .fallback
    cmp ax,[ss:si+0Ah]
    jbe .output_count
    mov ax,[ss:si+0Ah]
.output_count:
    mov [ss:bp-12],ax
    mov dx,cx
    add dx,ax
    cmp dx,1000h
    ja .fallback
    mov dx,bx
    add dx,ax
    cmp dx,1000h
    ja .fallback
    mov dx,di
    add dx,ax
    jnc .output_end
    or dx,dx
    jnz .fallback
.output_end:
     ; Normalize output start to its physical paragraph. State/stack aliases
     ; through different ES values must receive the original per-byte updates.
    mov dx,es
    mov ax,di
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add dx,ax
    jc .fallback
    mov ax,ss
    sub dx,ax
    cmp dx,0FFFEh
    jae .fallback             ; <=31 bytes before SS may reach its first bytes
    cmp dx,1000h
    jae .copy_setup          ; physically outside the SS 64KiB segment
    shl dx,1
    shl dx,1
    shl dx,1
    shl dx,1
    mov ax,di
    and ax,15
    or dx,ax
    cmp dx,0A4Fh             ; start+17 may reach control words0A60..0A75
    jb .stack_guard
    cmp dx,0A76h
    jb .fallback
.stack_guard:
    mov ax,sp
    sub ax,17
    jc .fallback
    cmp dx,ax
    jb .copy_setup
    mov ax,si
    add ax,12
    jc .fallback
    cmp dx,ax
    jbe .fallback
.copy_setup:
    mov si,cx
    add si,08E0Ah
    add bx,08E0Ah
    mov cx,[ss:bp-12]
    add bx,cx
     ; Each byte has the same five-byte encoding. Enter exactly length
     ; copies before copy_end, preserving read/output/ring order and overlap.
     ; Qualification above guarantees1..18 bytes and no index/output wrap.
    mov dx,cx
    shl cx,1
    shl cx,1
    add cx,dx
    neg cx
    add cx,.copy_end
    jmp cx
.copy:
%assign LZ_BACK 18
%rep 18
    lodsb
    stosb
    mov [bx-LZ_BACK],al
%assign LZ_BACK LZ_BACK-1
%endrep
.copy_end:
    mov dx,[ss:bp-6]
    mov dl,al
    sub bx,08E0Ah
    and bx,0FFFh
    sub si,08E0Ah
    and si,0FFFh
    mov cx,si
    mov si,[ss:bp]
    mov ax,[ss:bp-12]
    add [ss:si-2],ax
    sub [ss:si+0Ah],ax
    dec ax
    sub [ss:0A72h],ax         ; final byte is decremented by original567D
    mov ax,[ss:bp-2]
    mov si,[ss:bp-4]
    mov sp,bp
    pop bp
    cmp word [ss:bp+0Ah],0
    retf
.fallback:
    mov ax,[ss:bp-2]
    mov si,[ss:bp-4]
    mov dx,[ss:bp-6]
    mov cx,[ss:bp-8]
    mov bx,[ss:bp-10]
    mov sp,bp
    pop bp
    jmp .reference
.reference:
     ; Short/rejected match: retain per-byte counter timing and explicit
     ; forward increments. SI replaces the two CX/BX exchanges per byte.
    push si
    mov si,cx
.reference_loop:
    mov dl,[si-071F6h]
    inc si
    and si,0FFFh
    mov [es:di],dl
    inc di
    mov [bx-071F6h],dl
    inc bx
    and bx,0FFFh
    inc word [ss:bp-2]
    dec word [ss:bp+0Ah]
    db 74h
    db .reference_finish-($+1)
    dec word [ss:0A72h]
    db 79h
    db .reference_loop-($+1)
     ; The caller performs this last decrement at original567D.
    inc word [ss:0A72h]
    cmp word [ss:bp+0Ah],0
.reference_finish:
    mov cx,si
    pop si
    retf
.low_parent:
    cmp bp,0A60h
    jae .single_byte
    jmp .normal_parent
.single_byte:
     ; Whole/partial aliases between either parent counter and decoder state
     ; take one exact original byte, with no deferred state updates.
    xchg cx,bx
    mov dl,[bx-071F6h]
    inc bx
    and bx,0FFFh
    mov [es:di],dl
    inc di
    xchg cx,bx
    mov [bx-071F6h],dl
    inc bx
    and bx,0FFFh
    inc word [ss:bp-2]
    dec word [ss:bp+0Ah]
    retf
