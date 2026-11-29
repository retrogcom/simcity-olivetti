 ; Direct opaque partial tile copies after native_tile's validated clip scan.
 ; Only wholly onscreen byte-aligned tiles with zero caller trims reach here.
 ; List is a signed-inclusive union, at most64records, FFFF top sentinel.
 ; Cursor callbacks switch/restore the clip pointer without changing this list.
 ; Repeated/overlapping intersections are safe because every draw is COPY.
 ; All scratch is52bytes below the existing20bytes of saved registers.
 ; No cached clip state, shared pixel scratch, ROP/trim writes, calls or ports.
%define TC_LIST -22
%define TC_SEG -24
%define TC_LEFT -26
%define TC_MASK -28
%define TC_TOP -30
%define TC_HEIGHT -32
%define TC_BANKS -34
%define TC_PLANE -36
%define TC_TILE -38
%define TC_XBYTE -40
%define TC_PLAN -42
%define TC_BANKLEFT -44
%define TC_PLANS -68
%define TC_ADJUST -70
%define TC_HANDLER -72

native_tile_partial:
    sub sp,52
    mov ax,[cs:clip_seg]
    mov es,ax
    mov ax,[es:0C38h]
    mov [ss:bp+TC_LIST],ax
    mov ax,[es:0C3Ah]
    mov [ss:bp+TC_SEG],ax
    mov word [ss:bp+TC_LEFT],64
    mov ax,[ss:bp+6]
    shl ax,1
    shl ax,1
    shl ax,1
    mov [ss:bp+TC_TILE],ax
    mov ax,[ss:bp+8]
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp+TC_XBYTE],ax
.record:
    mov es,[ss:bp+TC_SEG]
    mov si,[ss:bp+TC_LIST]
    cmp si,0FFFEh
    ja .fallback
    cmp word [es:si],0FFFFh
    je .done
    cmp si,0FFF8h
    ja .fallback
    mov ax,[es:si]
    cmp ax,[es:si+4]
    jg .fallback
    mov ax,[es:si+2]
    cmp ax,[es:si+6]
    jg .fallback
    mov ax,si
    add ax,8
    jc .fallback
    mov [ss:bp+TC_LIST],ax
     ; Vertical intersection, constrained to the already visible16-pixel tile.
    mov ax,[es:si]
    cmp ax,[ss:bp+10]
    jge .top
    mov ax,[ss:bp+10]
.top:
    mov bx,[ss:bp+10]
    add bx,15
    cmp bx,[es:si+4]
    jle .bottom
    mov bx,[es:si+4]
.bottom:
    cmp ax,bx
    jg .next_record
    mov [ss:bp+TC_TOP],ax
    sub bx,ax
    inc bx
    mov [ss:bp+TC_HEIGHT],bx
    mov ax,[es:si+2]
    cmp ax,[ss:bp+8]
    jge .left
    mov ax,[ss:bp+8]
.left:
    mov bx,[ss:bp+8]
    add bx,15
    cmp bx,[es:si+6]
    jle .right
    mov bx,[es:si+6]
.right:
    cmp ax,bx
    jg .next_record
    sub ax,[ss:bp+8]
    mov cx,ax
    mov ax,0FFFFh
    shr ax,cl
    sub bx,[ss:bp+8]
    mov cx,15
    sub cx,bx
    mov dx,0FFFFh
    shl dx,cl
    and ax,dx
    xchg al,ah                    ; coverage in native little-endian tile order
    mov word [ss:bp+TC_ADJUST],0
    test al,al
    jnz .mask_nonzero
    xchg al,ah
    mov word [ss:bp+TC_ADJUST],1
.mask_nonzero:
    mov [ss:bp+TC_MASK],ax
    test ah,ah
    jnz .word
    mov dx,.byte_masked
    cmp al,0FFh
    jne .handler
    mov dx,.byte_copy
    jmp .handler
.word:
    mov dx,.word_masked
    cmp ax,0FFFFh
    jne .handler
    mov dx,.word_copy
.handler:
    mov [ss:bp+TC_HANDLER],dx
     ; Each6-byte plan is destination,source,rowcount for one relative bank.
    lea si,[bp+TC_PLANS]
    xor bx,bx
.plan:
    mov dx,[ss:bp+TC_TOP]
    add dx,bx
    mov di,dx
    shl di,1
    mov ax,[cs:egc_rows+di]
    add ax,[ss:bp+TC_XBYTE]
    add ax,[ss:bp+TC_ADJUST]
    mov [ss:si],ax
    mov ax,dx
    sub ax,[ss:bp+10]
    mov di,ax
    and di,3
    shl di,1
    shl di,1
    shl di,1
    shr ax,1
    shr ax,1
    shl ax,1
    add ax,di
    add ax,[ss:bp+TC_ADJUST]
    mov [ss:si+2],ax
    mov ax,[ss:bp+TC_HEIGHT]
    dec ax
    sub ax,bx
    shr ax,1
    shr ax,1
    inc ax
    mov [ss:si+4],ax
    add si,6
    inc bx
    cmp bx,[ss:bp+TC_HEIGHT]
    jae .plans_ready
    cmp bx,4
    jb .plan
.plans_ready:
    mov [ss:bp+TC_BANKS],bx
    mov word [ss:bp+TC_PLANE],0
.plane:
    mov bx,[ss:bp+TC_PLANE]
    mov si,[ss:bp+TC_TILE]
    mov ds,[cs:tile_index+bx+si]
    push cx
    mov cl,10
    shl bx,cl
    pop cx
    add bx,0A000h
    mov es,bx
    lea bx,[bp+TC_PLANS]
    mov [ss:bp+TC_PLAN],bx
    mov ax,[ss:bp+TC_BANKS]
    mov [ss:bp+TC_BANKLEFT],ax
.bank:
    mov bx,[ss:bp+TC_PLAN]
    mov di,[ss:bx]
    mov si,[ss:bx+2]
    mov cx,[ss:bx+4]
    mov bx,[ss:bp+TC_MASK]
    jmp word [ss:bp+TC_HANDLER]
.word_copy:
    movsw
    add di,78
    loop .word_copy
    jmp .next_bank
.word_masked:
    lodsw
    mov dx,[es:di]
    xor ax,dx
    and ax,bx
    xor ax,dx
    mov [es:di],ax
    add di,80
    loop .word_masked
    jmp .next_bank
.byte_copy:
    movsb
    inc si
    add di,79
    loop .byte_copy
    jmp .next_bank
.byte_masked:
    lodsb
    mov dl,[es:di]
    xor al,dl
    and al,bl
    xor al,dl
    mov [es:di],al
    inc si
    add di,80
    loop .byte_masked
.next_bank:
    add word [ss:bp+TC_PLAN],6
    dec word [ss:bp+TC_BANKLEFT]
    jnz .bank
    add word [ss:bp+TC_PLANE],2
    cmp word [ss:bp+TC_PLANE],8
    jb .plane
.next_record:
    dec word [ss:bp+TC_LEFT]
    jnz .record
.fallback:
    add sp,52
    jmp native_tile.fallback
.done:
    add sp,52
    jmp native_tile.done
