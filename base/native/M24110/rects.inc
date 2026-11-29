 ; Native EGC rectangle/span replacements; no data tables or hardware ports.
 ; Inclusive signed coordinates, logical640xEGC_LOGICAL_HEIGHT, far cdecl caller cleanup.
 ; Requires EGC_ENTER/EXIT, egc_rows, egc_putpixel. All scratch is per-call stack.
 ; Pattern phase remains DS0512h+(id&15)*16+(screen_y&3)*2.
%define ER_MODE -2
%define ER_XBYTE -4
%define ER_NBYTE -6
%define ER_Y0 -8
%define ER_Y1 -10
%define ER_LEFT -12
%define ER_RIGHT -14
%define ER_COPYPROC -16
%define ER_HEAD -18
%define ER_WORDS -20
%define ER_TAIL -22
%define ER_ADVANCE -24
%define ER_FG -26
%define ER_BG -28
%define ER_PATTERN -30
%define ER_BANKS -32
%define ER_PLAN -34
%define ER_SEG -36
%define ER_BIT -38
%define ER_LAND -40
%define ER_LXOR -42
%define ER_RAND -44
%define ER_RXOR -46
%define ER_BANKLEFT -48
%define ER_PLANS -84

 ; Edge coefficient bytes implement (destination AND keep) XOR replacement.
 ; DI increments once. AX/BX coefficients and DX row count survive.
%macro EGC_RECT_EDGE 3
    cmp byte [ss:bp+%1],0FFh
    je %%done
    mov cl,[es:di]
    and cl,[ss:bp+%2]
    xor cl,[ss:bp+%3]
    mov [es:di],cl
    inc di
%%done:
%endmacro

 ; Emit a byte or word interior operation. Word interiors are destination-aligned.
%macro EGC_RECT_BYTE 1
%ifidni %1,copy
    stosb
%elifidni %1,and
    and [es:di],bl
    inc di
%elifidni %1,or
    or [es:di],al
    inc di
%else
    xor [es:di],al
    inc di
%endif
%endmacro
%macro EGC_RECT_ROWS 1
%%row:
    EGC_RECT_EDGE ER_LEFT,ER_LAND,ER_LXOR
    cmp word [ss:bp+ER_HEAD],0
    je %%words
    EGC_RECT_BYTE %1
%%words:
    mov cx,[ss:bp+ER_WORDS]
%ifidni %1,copy
    rep stosw
%else
    jcxz %%words_done
%%word:
%ifidni %1,and
    and [es:di],bx
%elifidni %1,or
    or [es:di],ax
%else
    xor [es:di],ax
%endif
    add di,2
    loop %%word
%%words_done:
%endif
    cmp word [ss:bp+ER_TAIL],0
    je %%right
    EGC_RECT_BYTE %1
%%right:
    EGC_RECT_EDGE ER_RIGHT,ER_RAND,ER_RXOR
    add di,[ss:bp+ER_ADVANCE]
    dec dx
    jnz %%row
    jmp egc_rect_next_bank
%endmacro

egc_fill:
    EGC_ENTER 84
    call cursor_touch_rect
    mov word [ss:bp+ER_MODE],0
    mov ax,[ss:bp+6]
    cmp ax,[ss:bp+10]
    jne egc_rect_small_try
    mov dx,[ss:bp+8]
    cmp dx,[ss:bp+12]
    jne egc_rect_small_try
     ; Frequent minimap1x1 draws avoid all rectangle/bank-plan overhead.
    cmp ax,640
    jae egc_rect_done
    cmp dx,EGC_LOGICAL_HEIGHT
    jae egc_rect_done
    mov di,dx
    shl di,1
    mov di,[cs:egc_rows+di]
    mov bx,ax
    shr bx,1
    shr bx,1
    shr bx,1
    add di,bx
    and ax,7
    mov cl,al
    mov bl,80h
    shr bl,cl
    mov bh,bl
    not bh
    mov dl,[ss:bp+14]
    mov ax,0A000h
    mov cx,4
.single_plane:
    mov es,ax
    test dl,1
    jz .single_zero
    or [es:di],bl
    jmp .single_next
.single_zero:
    and [es:di],bh
.single_next:
    shr dl,1
    add ax,0800h
    loop .single_plane
    jmp egc_rect_done

 ; Frequent minimap2x2..4x4 updates use one mask perplane and one row-table
 ; lookup perrow. Qualify only ordered, fully onscreen spans; general geometry
 ; retains reversed/clipped semantics. Cross-byte spans use a16-bit mask.
egc_rect_small_try:
    mov ax,[ss:bp+10]
    sub ax,[ss:bp+6]
    cmp ax,3
    ja egc_rect_solid_general
    inc ax
    mov dx,[ss:bp+12]
    sub dx,[ss:bp+8]
    cmp dx,3
    ja egc_rect_solid_general
    inc dx
    mov [ss:bp+ER_BANKS],dx
    cmp word [ss:bp+6],0
    jl egc_rect_solid_general
    cmp word [ss:bp+8],0
    jl egc_rect_solid_general
    cmp word [ss:bp+10],639
    ja egc_rect_solid_general
    cmp word [ss:bp+12],EGC_LOGICAL_HEIGHT-1
    ja egc_rect_solid_general
    mov bx,0FFFFh
    mov cl,16
    sub cl,al
    shl bx,cl
    mov cx,[ss:bp+6]
    and cx,7
    shr bx,cl
    xchg bl,bh
    mov si,[ss:bp+8]
    shl si,1
    mov [ss:bp+ER_PLAN],si
    mov di,[ss:bp+6]
    shr di,1
    shr di,1
    shr di,1
    mov [ss:bp+ER_XBYTE],di
    mov dl,[ss:bp+14]
    mov ax,0A000h
    test bh,bh
    jz egc_rect_small_byte_plane

egc_rect_small_word_plane:
    mov es,ax
    mov si,[ss:bp+ER_PLAN]
    mov cx,[ss:bp+ER_BANKS]
    test dl,1
    jnz .set
    not bx
.clear:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    and [es:di],bx
    add si,2
    loop .clear
    not bx
    jmp .next
.set:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    or [es:di],bx
    add si,2
    loop .set
.next:
    shr dl,1
    add ax,0800h
    cmp ax,0C000h
    jb egc_rect_small_word_plane
    jmp egc_rect_done

egc_rect_small_byte_plane:
    mov es,ax
    mov si,[ss:bp+ER_PLAN]
    mov cx,[ss:bp+ER_BANKS]
    test dl,1
    jnz .set
    not bl
.clear:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    and [es:di],bl
    add si,2
    loop .clear
    not bl
    jmp .next
.set:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    or [es:di],bl
    add si,2
    loop .set
.next:
    shr dl,1
    add ax,0800h
    cmp ax,0C000h
    jb egc_rect_small_byte_plane
    jmp egc_rect_done

egc_rect_solid_general:
    mov ax,[ss:bp+14]
    mov [ss:bp+ER_FG],ax
    jmp egc_rect_geometry

egc_pattern_fill:
    EGC_ENTER 84
    call cursor_touch_rect
    jmp egc_thematic6_try
%include "thematic_pattern.inc"
egc_pattern_general:
    mov word [ss:bp+ER_MODE],1
    jmp egc_rect_pattern_setup
egc_pattern_transparent:
    EGC_ENTER 84
    call cursor_touch_rect
    mov word [ss:bp+ER_MODE],2
    jmp egc_rect_pattern_setup
egc_invert:
    EGC_ENTER 84
    call cursor_touch_rect
    mov word [ss:bp+ER_MODE],3
    jmp egc_rect_geometry

egc_rect_pattern_setup:
    mov ax,[0124h]
    mov [ss:bp+ER_FG],ax
    mov ax,[0126h]
    mov [ss:bp+ER_BG],ax
    mov ax,[ss:bp+14]
    and ax,15
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    add ax,0512h
    mov [ss:bp+ER_PATTERN],ax

egc_rect_geometry:
    mov ax,[ss:bp+6]
    mov bx,[ss:bp+10]
    cmp ax,bx
    jle .xordered
    xchg ax,bx
.xordered:
    cmp ax,0
    jge .xlow
    xor ax,ax
.xlow:
    cmp bx,639
    jle .xhigh
    mov bx,639
.xhigh:
    cmp ax,bx
    jg egc_rect_done
    mov di,ax
    shr di,1
    shr di,1
    shr di,1
    mov [ss:bp+ER_XBYTE],di
    mov dx,bx
    shr dx,1
    shr dx,1
    shr dx,1
    sub dx,di
    inc dx
    mov [ss:bp+ER_NBYTE],dx
    mov cl,al
    and cl,7
    mov al,0FFh
    shr al,cl
    mov [ss:bp+ER_LEFT],al
    mov cl,bl
    and cl,7
    xor cl,7
    mov al,0FFh
    shl al,cl
    mov [ss:bp+ER_RIGHT],al
    cmp dx,1
    jne .separate_edges
    and [ss:bp+ER_LEFT],al
    mov byte [ss:bp+ER_RIGHT],0FFh
.separate_edges:
    mov cx,dx
    cmp byte [ss:bp+ER_LEFT],0FFh
    je .left_whole
    dec cx
    inc di
.left_whole:
    cmp byte [ss:bp+ER_RIGHT],0FFh
    je .right_whole
    dec cx
.right_whole:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_select
    mov word [ss:bp+ER_HEAD],0
    jcxz .interior_empty
    test di,1
    jz .interior_empty
    mov word [ss:bp+ER_HEAD],1
    dec cx
.interior_empty:
    mov ax,cx
    and ax,1
    mov [ss:bp+ER_TAIL],ax
    shr cx,1
    mov [ss:bp+ER_WORDS],cx
    mov ax,80
    sub ax,dx
    mov [ss:bp+ER_ADVANCE],ax
    mov ax,[ss:bp+8]
    mov bx,[ss:bp+12]
    cmp ax,bx
    jle .yordered
    xchg ax,bx
.yordered:
    cmp ax,0
    jge .ylow
    xor ax,ax
.ylow:
    cmp bx,EGC_LOGICAL_HEIGHT-1
    jle .yhigh
    mov bx,EGC_LOGICAL_HEIGHT-1
.yhigh:
    cmp ax,bx
    jg egc_rect_done
    mov [ss:bp+ER_Y0],ax
    mov [ss:bp+ER_Y1],bx
     ; A bank plan is {first offset, row count, pattern byte, unused},8 bytes.
     ; Scanline banks have stride80 and a constant4-row pattern phase.
    lea si,[bp+ER_PLANS]
    xor dx,dx
.plan:
    mov di,ax
    shl di,1
    mov cx,[cs:egc_rows+di]
    add cx,[ss:bp+ER_XBYTE]
    mov [ss:si],cx
    mov cx,bx
    sub cx,ax
    shr cx,1
    shr cx,1
    inc cx
    mov [ss:si+2],cx
    cmp word [ss:bp+ER_MODE],1
    jb .plan_done
    cmp word [ss:bp+ER_MODE],2
    ja .plan_done
    mov di,ax
    and di,3
    shl di,1
    add di,[ss:bp+ER_PATTERN]
    mov cl,[di]
    mov [ss:si+4],cl
.plan_done:
    add si,8
    inc dx
    inc ax
    cmp ax,bx
    jg .plans_ready
    cmp dx,4
    jb .plan
.plans_ready:
    mov [ss:bp+ER_BANKS],dx
    mov word [ss:bp+ER_SEG],0A000h
    mov word [ss:bp+ER_BIT],1

egc_rect_plane:
    mov es,[ss:bp+ER_SEG]
    lea si,[bp+ER_PLANS]
    mov [ss:bp+ER_PLAN],si
    mov ax,[ss:bp+ER_BANKS]
    mov [ss:bp+ER_BANKLEFT],ax

egc_rect_bank:
    mov si,[ss:bp+ER_PLAN]
    mov di,[ss:si]
    mov dx,[ss:si+2]
    mov bx,[ss:bp+ER_BIT]
    cmp word [ss:bp+ER_MODE],0
    je .solid
    cmp word [ss:bp+ER_MODE],3
    je .invert
    mov al,[ss:si+4]
    cmp word [ss:bp+ER_MODE],2
    je .transparent
    mov ah,al
    test [ss:bp+ER_FG],bl
    jnz .fg_ready
    xor al,al
.fg_ready:
    test [ss:bp+ER_BG],bl
    jz .opaque_ready
    not ah
    or al,ah
.opaque_ready:
    mov ah,al
    xor bx,bx
    jmp .coefficients
.solid:
    xor ax,ax
    test [ss:bp+ER_FG],bl
    jz .solid_ready
    dec ax
.solid_ready:
    xor bx,bx
    jmp .coefficients
.invert:
    mov ax,0FFFFh
    mov bx,ax
    jmp .coefficients
.transparent:
    test al,al
    jz egc_rect_next_bank
    mov ah,al
    test [ss:bp+ER_FG],bl
    mov bx,ax
    not bx
    jnz .coefficients              ; MOV/NOT preserve the FG test flags
    xor ax,ax
.coefficients:
     ; AX/XOR, BX/AND are repeated-byte coefficients, constant for this bank.
    cmp word [ss:bp+ER_NBYTE],1
    je egc_rect_one_byte
    mov cl,[ss:bp+ER_LEFT]
    mov ch,cl
    not ch
    or ch,bl
    and cl,al
    mov [ss:bp+ER_LAND],ch
    mov [ss:bp+ER_LXOR],cl
    mov cl,[ss:bp+ER_RIGHT]
    mov ch,cl
    not ch
    or ch,bl
    and cl,al
    mov [ss:bp+ER_RAND],ch
    mov [ss:bp+ER_RXOR],cl
    test bx,bx
    jz egc_rect_copy_rows
    test ax,ax
    jz egc_rect_and_rows
    cmp bx,0FFFFh
    je egc_rect_xor_rows
    jmp egc_rect_or_rows

 ; COPY geometry is constant across every bank/plane row. Lazily select its
 ; exact edge/head/tail sequence on the first COPY bank, using the old unused
 ; interior-count local. Other operations and tiny fills incur no extra setup.
%macro EGC_RECT_COPY_FIXED 4
%%row:
%if %1
    mov cl,[es:di]
    and cl,[ss:bp+ER_LAND]
    xor cl,[ss:bp+ER_LXOR]
    mov [es:di],cl
    inc di
%endif
%if %2
    stosb
%endif
    mov cx,[ss:bp+ER_WORDS]
    rep stosw
%if %3
    stosb
%endif
%if %4
    mov cl,[es:di]
    and cl,[ss:bp+ER_RAND]
    xor cl,[ss:bp+ER_RXOR]
    mov [es:di],cl
    inc di
%endif
    add di,[ss:bp+ER_ADVANCE]
    dec dx
    jnz %%row
    jmp egc_rect_next_bank
%endmacro

egc_rect_copy_rows:
    jmp word [ss:bp+ER_COPYPROC]
egc_rect_copy_select:
    cmp byte [ss:bp+ER_LEFT],0FFh
    jne .select_0_0
    cmp word [ss:bp+ER_HEAD],0
    jne .select_1_0
    cmp word [ss:bp+ER_TAIL],0
    jne .select_2_0
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_0
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed0
    jmp egc_rect_copy_fixed0
.select_3_0:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed8
    jmp egc_rect_copy_fixed8
.select_2_0:
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_4
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed4
    jmp egc_rect_copy_fixed4
.select_3_4:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed12
    jmp egc_rect_copy_fixed12
.select_1_0:
    cmp word [ss:bp+ER_TAIL],0
    jne .select_2_2
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_2
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed2
    jmp egc_rect_copy_fixed2
.select_3_2:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed10
    jmp egc_rect_copy_fixed10
.select_2_2:
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_6
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed6
    jmp egc_rect_copy_fixed6
.select_3_6:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed14
    jmp egc_rect_copy_fixed14
.select_0_0:
    cmp word [ss:bp+ER_HEAD],0
    jne .select_1_1
    cmp word [ss:bp+ER_TAIL],0
    jne .select_2_1
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_1
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed1
    jmp egc_rect_copy_fixed1
.select_3_1:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed9
    jmp egc_rect_copy_fixed9
.select_2_1:
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_5
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed5
    jmp egc_rect_copy_fixed5
.select_3_5:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed13
    jmp egc_rect_copy_fixed13
.select_1_1:
    cmp word [ss:bp+ER_TAIL],0
    jne .select_2_3
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_3
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed3
    jmp egc_rect_copy_fixed3
.select_3_3:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed11
    jmp egc_rect_copy_fixed11
.select_2_3:
    cmp byte [ss:bp+ER_RIGHT],0FFh
    jne .select_3_7
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed7
    jmp egc_rect_copy_fixed7
.select_3_7:
    mov word [ss:bp+ER_COPYPROC],egc_rect_copy_fixed15
    jmp egc_rect_copy_fixed15
egc_rect_copy_fixed0:
    EGC_RECT_COPY_FIXED 0,0,0,0
egc_rect_copy_fixed1:
    EGC_RECT_COPY_FIXED 1,0,0,0
egc_rect_copy_fixed2:
    EGC_RECT_COPY_FIXED 0,1,0,0
egc_rect_copy_fixed3:
    EGC_RECT_COPY_FIXED 1,1,0,0
egc_rect_copy_fixed4:
    EGC_RECT_COPY_FIXED 0,0,1,0
egc_rect_copy_fixed5:
    EGC_RECT_COPY_FIXED 1,0,1,0
egc_rect_copy_fixed6:
    EGC_RECT_COPY_FIXED 0,1,1,0
egc_rect_copy_fixed7:
    EGC_RECT_COPY_FIXED 1,1,1,0
egc_rect_copy_fixed8:
    EGC_RECT_COPY_FIXED 0,0,0,1
egc_rect_copy_fixed9:
    EGC_RECT_COPY_FIXED 1,0,0,1
egc_rect_copy_fixed10:
    EGC_RECT_COPY_FIXED 0,1,0,1
egc_rect_copy_fixed11:
    EGC_RECT_COPY_FIXED 1,1,0,1
egc_rect_copy_fixed12:
    EGC_RECT_COPY_FIXED 0,0,1,1
egc_rect_copy_fixed13:
    EGC_RECT_COPY_FIXED 1,0,1,1
egc_rect_copy_fixed14:
    EGC_RECT_COPY_FIXED 0,1,1,1
egc_rect_copy_fixed15:
    EGC_RECT_COPY_FIXED 1,1,1,1
egc_rect_and_rows:
    EGC_RECT_ROWS and
egc_rect_or_rows:
    EGC_RECT_ROWS or
egc_rect_xor_rows:
    EGC_RECT_ROWS xor

 ; Narrow spans touch each addressed byte exactly once perplane/row, rather
 ; than composing each pixel. Effective edge coefficients are bank constants.
egc_rect_one_byte:
    mov cl,[ss:bp+ER_LEFT]
    mov ch,cl
    not ch
    or bl,ch
    and al,cl
    mov cx,dx
    test bl,bl
    jz .copy
    test al,al
    jz .and
    cmp bl,0FFh
    je .xor
    mov ah,bl
    not ah
    cmp al,ah
    je .or
%macro NARROW_ROW 2
%ifidni %1,mixed
    mov ah,[es:di+%2]
    and ah,bl
    xor ah,al
    mov [es:di+%2],ah
%elifidni %1,copy
    mov [es:di+%2],al
%elifidni %1,and
    and [es:di+%2],bl
%elifidni %1,or
    or [es:di+%2],al
%else
    xor [es:di+%2],al
%endif
%endmacro
%macro NARROW_ROWS 2
%1:
    mov dx,cx
    and dx,3
    shr cx,1
    shr cx,1
    jcxz %%tail
%%four:
    NARROW_ROW %2,0
    NARROW_ROW %2,80
    NARROW_ROW %2,160
    NARROW_ROW %2,240
    add di,320
    loop %%four
%%tail:
    mov cx,dx
    jcxz %%done
%%one:
    NARROW_ROW %2,0
    add di,80
    loop %%one
%%done:
    jmp egc_rect_next_bank
%endmacro
    NARROW_ROWS .mixed,mixed
    NARROW_ROWS .copy,copy
.and:
    cmp bl,0FFh
    je egc_rect_next_bank
    NARROW_ROWS .and_row,and
    NARROW_ROWS .or,or
    NARROW_ROWS .xor,xor

egc_rect_next_bank:
    add word [ss:bp+ER_PLAN],8
    dec word [ss:bp+ER_BANKLEFT]
    jnz egc_rect_bank
    add word [ss:bp+ER_SEG],0800h
    shl word [ss:bp+ER_BIT],1
    cmp word [ss:bp+ER_BIT],16
    jb egc_rect_plane

egc_rect_done:
    EGC_EXIT

 ; Ordered wholly visible opaque spans of at most8x8 need no bank plans.
 ; BX is the complement of coverage; SI is twice the current screenY.
 ; Each plane is classified once as constant0, constant1, P or complementP.
%macro EGC_PATTERN_SMALL_PLANE 1
egc_pattern_small_%1_plane:
    mov es,[ss:bp+ER_SEG]
    mov si,[ss:bp+ER_PLAN]
    mov cx,[ss:bp+ER_BANKS]
    mov dx,[ss:bp+ER_BIT]
    test [ss:bp+ER_FG],dl
    jz %%constant
    xor al,al
    test [ss:bp+ER_BG],dl
    jz %%variable_ready
    dec al
%%variable_ready:
    mov [ss:bp+ER_MODE],al
%ifidni %1,byte
    test bl,bl
    jz %%variable_full
%endif
%%variable:
    mov di,si
    and di,6
    add di,[ss:bp+ER_PATTERN]
    mov al,[di]
    xor al,[ss:bp+ER_MODE]
%ifidni %1,word
    mov ah,al
    and ax,[ss:bp+ER_LEFT]
%else
    and al,[ss:bp+ER_LEFT]
%endif
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
%ifidni %1,word
    mov dx,[es:di]
    and dx,bx
    or dx,ax
    mov [es:di],dx
%else
    mov dl,[es:di]
    and dl,bl
    or dl,al
    mov [es:di],dl
%endif
    add si,2
    loop %%variable
    jmp %%next
%%constant:
    test [ss:bp+ER_BG],dl
    jnz %%set
%ifidni %1,byte
    test bl,bl
    jnz %%clear
    xor al,al
    jmp %%constant_full
%endif
%%clear:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
%ifidni %1,word
    and [es:di],bx
%else
    and [es:di],bl
%endif
    add si,2
    loop %%clear
    jmp %%next
%%set:
%ifidni %1,byte
    test bl,bl
    jnz %%set_masked
    mov al,0FFh
    jmp %%constant_full
%%set_masked:
%endif
    not bx
%%set_row:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
%ifidni %1,word
    or [es:di],bx
%else
    or [es:di],bl
%endif
    add si,2
    loop %%set_row
    not bx
    jmp %%next
%ifidni %1,byte
%%variable_full:
    mov di,si
    and di,6
    add di,[ss:bp+ER_PATTERN]
    mov al,[di]
    xor al,[ss:bp+ER_MODE]
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    mov [es:di],al
    add si,2
    loop %%variable_full
    jmp %%next
%%constant_full:
    mov di,[cs:egc_rows+si]
    add di,[ss:bp+ER_XBYTE]
    mov [es:di],al
    add si,2
    loop %%constant_full
%endif
%%next:
    add word [ss:bp+ER_SEG],0800h
    shl word [ss:bp+ER_BIT],1
    cmp word [ss:bp+ER_BIT],16
    jb egc_pattern_small_%1_plane
    jmp egc_rect_done
%endmacro

egc_pattern_small_try:
    mov ax,[ss:bp+10]
    sub ax,[ss:bp+6]
    cmp ax,7
    ja egc_pattern_general
    mov dx,[ss:bp+12]
    sub dx,[ss:bp+8]
    cmp dx,7
    ja egc_pattern_general
    cmp word [ss:bp+6],0
    jl egc_pattern_general
    cmp word [ss:bp+8],0
    jl egc_pattern_general
    cmp word [ss:bp+10],639
    ja egc_pattern_general
    cmp word [ss:bp+12],EGC_LOGICAL_HEIGHT-1
    ja egc_pattern_general
    inc ax
    inc dx
    mov [ss:bp+ER_BANKS],dx
    mov bx,0FFFFh
    mov cl,16
    sub cl,al
    shl bx,cl
    mov cx,[ss:bp+6]
    and cx,7
    shr bx,cl
    xchg bl,bh
    mov [ss:bp+ER_LEFT],bx
    mov si,[ss:bp+8]
    shl si,1
    mov [ss:bp+ER_PLAN],si
    mov di,[ss:bp+6]
    shr di,1
    shr di,1
    shr di,1
    mov [ss:bp+ER_XBYTE],di
    mov ax,[0126h]
    mov [ss:bp+ER_BG],ax
    xor ax,[0124h]
    mov [ss:bp+ER_FG],ax
    mov ax,[ss:bp+14]
    and ax,15
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    add ax,0512h
    mov [ss:bp+ER_PATTERN],ax
    mov word [ss:bp+ER_SEG],0A000h
    mov word [ss:bp+ER_BIT],1
    test bh,bh
    not bx
    jz egc_pattern_small_byte_plane
    EGC_PATTERN_SMALL_PLANE word
    EGC_PATTERN_SMALL_PLANE byte


 ; Horizontal and vertical lines are inclusive solid spans. Preserve the
 ; original dominant-axis algorithm for other slopes (including tie behavior).
egc_line:
    push bp
    mov bp,sp
    call cursor_touch_rect
    push ax
    mov ax,[ss:bp+6]
    cmp ax,[ss:bp+10]
    je .span
    mov ax,[ss:bp+8]
    cmp ax,[ss:bp+12]
    je .span
    pop ax
    pop bp
    jmp egc_line_slow
.span:
    pop ax
    pop bp
    jmp egc_fill

egc_line_slow:
    EGC_ENTER 20
    mov ax,[ss:bp+6]
    mov bx,[ss:bp+10]
    mov dx,[ss:bp+8]
    mov si,[ss:bp+12]
    cmp ax,bx
    jle .order
    xchg ax,bx
    xchg dx,si
.order:
    mov [ss:bp-2],ax           ; currentx
    mov [ss:bp-4],dx           ; currenty
    sub bx,ax
    mov [ss:bp-6],bx           ; deltaX
    sub si,dx
    mov word [ss:bp-10],1      ; ystep
    jge .dy
    neg si
    mov word [ss:bp-10],-1
.dy:
    mov [ss:bp-8],si           ; absdeltaY
    mov word [ss:bp-12],0      ; accumulator
    mov ax,bx
    cmp bx,si
    jge .major
    mov ax,si
.major:
    mov [ss:bp-14],ax          ; major
    mov [ss:bp-16],ax          ; inclusive countdown
    shr ax,1
    mov [ss:bp-18],ax          ; halfmajor
.pixel:
    mov ax,[ss:bp-2]
    mov dx,[ss:bp-4]
    mov cl,[ss:bp+14]
    xor ch,ch
    call egc_putpixel
    mov ax,[ss:bp-6]
    cmp ax,[ss:bp-8]
    jl .ystep
    inc word [ss:bp-2]
    mov ax,[ss:bp-8]
    add [ss:bp-12],ax
    mov ax,[ss:bp-12]
    cmp ax,[ss:bp-18]
    jle .next
    mov ax,[ss:bp-14]
    sub [ss:bp-12],ax
    mov ax,[ss:bp-10]
    add [ss:bp-4],ax
    jmp .next
.ystep:
    mov ax,[ss:bp-10]
    add [ss:bp-4],ax
    mov ax,[ss:bp-6]
    add [ss:bp-12],ax
    mov ax,[ss:bp-12]
    cmp ax,[ss:bp-18]
    jle .next
    mov ax,[ss:bp-14]
    sub [ss:bp-12],ax
    inc word [ss:bp-2]
.next:
    dec word [ss:bp-16]
    jns .pixel
    EGC_EXIT

