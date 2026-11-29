 ; Small mono images for SimCity EGC, CPU286. Included separately from images.inc.
 ; Entry is inside images.inc's existing54-byte EGC_ENTER frame after complete
 ; source-range validation and game ROP/fg/bg/trim caching. No additional frame.
 ; Reject without changing locals or DS via root-provided fallback symbol.
 ; Kernel: width8/16, height1..16, no trims, wholly inside logical640xEGC_LOGICAL_HEIGHT.
 ; General/shifted small kernel rotates each source row once for all planes.
 ; Aligned8x8/8x14 COPY glyphs instead traverse planes: variable planes reread
 ; source bytes, constant planes skip source reads; ES is loaded four times.
 ; Coefficients and the selected ROP/geometry handler are computed once per call.

 ; Common menu glyphs bypass general image setup after equivalent bounded checks.
 ; EGC_ENTER54 is already active. Reject with DS/locals untouched, then execute
 ; the original common admission. Source payload may end exactly at10000h.
egc_glyph_select:
    cmp word [ss:bp+14],8
    jne egc_glyph_fallback
    mov cx,[ss:bp+16]
    cmp cx,14
    je .height_ok
    cmp cx,8
    jne egc_glyph_fallback
.height_ok:
    mov ax,[ss:bp+6]
    cmp ax,632
    ja egc_glyph_fallback
    mov ax,EGC_LOGICAL_HEIGHT
    sub ax,cx
    cmp [ss:bp+8],ax
    ja egc_glyph_fallback
    xor ax,ax
    sub ax,cx
    cmp [ss:bp+10],ax
    ja egc_glyph_fallback
     ; Paired row reads require nonaliased source. Normalize the source start
     ; to paragraphs and reject any byte intersecting physicalA0000..BFFFF.
     ; Carry means a start above1MiB, outside EGC, even with A20 disabled.
    mov ax,[ss:bp+10]
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add ax,[ss:bp+12]
    jc .source_outside_vram
    cmp ax,0C000h
    jae .source_outside_vram
    cmp ax,09FFFh
    jb .source_outside_vram
    jne egc_glyph_fallback
    mov ax,[ss:bp+10]
    and ax,15
    add ax,cx
    cmp ax,16
    ja egc_glyph_fallback
.source_outside_vram:
    cmp byte [011Bh],0
    jne egc_glyph_fallback
    mov ax,[012Ah]
    or ax,[012Ch]
    jnz egc_glyph_fallback
    test word [ss:bp+6],7
    jz .aligned
    call egc_glyph_source_separate
    jc egc_glyph_fallback
    jmp egc_glyph_shifted
.aligned:
    jmp egc_glyph_aligned
egc_glyph_fallback:
    mov word [ss:bp-2],1
    jmp egc_image_common

egc_mono_small_select:
    cmp word [ss:bp+14],8
    je .width_ok
    cmp word [ss:bp+14],16
    jne egc_mono_small_fallback
.width_ok:
    cmp word [ss:bp+16],16
    ja egc_mono_small_fallback
    cmp word [ss:bp-10],0
    jne egc_mono_small_fallback
    mov ax,[ss:bp-12]
    cmp ax,[ss:bp+14]
    jne egc_mono_small_fallback
    mov ax,640
    sub ax,[ss:bp+14]
    cmp [ss:bp+6],ax
    ja egc_mono_small_fallback
    mov ax,EGC_LOGICAL_HEIGHT
    sub ax,[ss:bp+16]
    cmp [ss:bp+8],ax
    ja egc_mono_small_fallback

egc_mono_small:
    mov al,[ss:bp-14]
    mov [ss:bp-42],al
     ; Expanded plane coefficient pair: (source AND variable) XOR background.
     ; Preserve existing cached colors until all four pairs have been prepared.
    mov al,[ss:bp-16]
    xor al,[ss:bp-18]
    mov dl,[ss:bp-18]
    shl al,1
    shl al,1
    shl al,1
    shl al,1
    shl dl,1
    shl dl,1
    shl dl,1
    shl dl,1
%assign MS_PLANE 0
%rep 4
    shl al,1
    sbb bx,bx
    mov [ss:bp-26-MS_PLANE*4],bx
    shl dl,1
    sbb bx,bx
    mov [ss:bp-28-MS_PLANE*4],bx
%assign MS_PLANE MS_PLANE+1
%endrep
     ; Frequent aligned8x8/8x14 COPY glyphs benefit from fixed-plane traversal.
    cmp byte [ss:bp-42],0
    jne .row_kernel
    cmp word [ss:bp+14],8
    jne .row_kernel
    test word [ss:bp+6],7
    jnz .row_kernel
    cmp word [ss:bp+16],8
    je egc_mono_glyph_aligned
    cmp word [ss:bp+16],14
    je egc_mono_glyph_aligned
.row_kernel:
    mov ax,[ss:bp+8]
    mov [ss:bp-2],ax           ; current visible y
    mov ax,[ss:bp+16]
    mov [ss:bp-4],ax           ; rows remaining
    mov si,[ss:bp+10]          ; source pointer retained across all rows
    mov ax,[ss:bp+14]
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-44],ax          ; source bytes per row1/2
    mov ax,[ss:bp+6]
    mov cx,ax
    and cx,7
    mov [ss:bp-8],cx           ; source rotation0..7
    shr ax,1
    shr ax,1
    shr ax,1
    mov [ss:bp-10],ax          ; destination byte column
    mov byte [ss:bp-16],0      ; third-byte mask, only used by geometry3
    cmp word [ss:bp+14],8
    je .width8
    mov bx,0FFFFh
    mov word [ss:bp-24],1      ; geometry1: complete16-bit destination
    or cl,cl
    jz .choose_rop
    shr bl,cl
    mov al,bl
    not al
    mov [ss:bp-16],al
    mov word [ss:bp-24],3      ; geometry3: first word plus masked third byte
    jmp .choose_rop
.width8:
    mov bx,00FFh
    ror bx,cl
    mov word [ss:bp-24],0      ; geometry0: complete8-bit destination
    or cl,cl
    jz .choose_rop
    mov word [ss:bp-24],2      ; geometry2: two masked destination bytes
.choose_rop:
    cmp byte [ss:bp-42],08h
    je .rop_and
    cmp byte [ss:bp-42],10h
    je .rop_or
    cmp byte [ss:bp-42],18h
    je .rop_xor

%macro MS_HANDLER 4
    mov ax,%1
    cmp word [ss:bp-24],0
    je egc_mono_small.selected
    mov ax,%2
    cmp word [ss:bp-24],1
    je egc_mono_small.selected
    mov ax,%3
    cmp word [ss:bp-24],2
    je egc_mono_small.selected
    mov ax,%4
    jmp egc_mono_small.selected
%endmacro
    MS_HANDLER egc_ms_copy8,egc_ms_copy16,egc_ms_copymask,egc_ms_copy24
.rop_and:
     ; AND preserves pixels outside the affected mask by supplying source ones.
    not bx
    not byte [ss:bp-16]
    MS_HANDLER egc_ms_and8,egc_ms_and16,egc_ms_andmask,egc_ms_and24
.rop_or:
    MS_HANDLER egc_ms_or8,egc_ms_or16,egc_ms_ormask,egc_ms_or24
.rop_xor:
    MS_HANDLER egc_ms_xor8,egc_ms_xor16,egc_ms_xormask,egc_ms_xor24
.selected:
    mov [ss:bp-22],ax          ; selected near handler; BX retains its mask
    mov ds,[ss:bp+12]
.row:
    mov cl,[ss:bp-8]
    cmp word [ss:bp-44],1
    jne .source_word
    xor ax,ax
    lodsb
    jmp .source_ready
.source_word:
    lodsw
.source_ready:
     ; A16-bit rotate gives the first two destination bytes. For width16 at
     ; nonzero phase, the third byte is AL again, with only its high bits used.
     ; Masks exclude the rotated-in bits at the left edge.
    ror ax,cl
    mov [ss:bp-18],ax
    mov di,[ss:bp-2]
    shl di,1
    mov di,[cs:egc_rows+di]
    add di,[ss:bp-10]
%assign MS_PLANE 0
%rep 4
    mov es,[cs:egc_reverse_planes+MS_PLANE*2]
    mov ax,[ss:bp-18]
    and ax,[ss:bp-26-MS_PLANE*4]
    xor ax,[ss:bp-28-MS_PLANE*4]
    call word [ss:bp-22]
%assign MS_PLANE MS_PLANE+1
%endrep
    inc word [ss:bp-2]
    dec word [ss:bp-4]
    jnz .row
    EGC_EXIT

 ; Helpers retain BX/SI/DI/BP/DS/ES. AX/CX/DX are scratch. No source reads here.
 ; Complete bytes/words have no mask overhead and COPY does not read VRAM.
egc_ms_copy8:
    mov [es:di],al
    ret
egc_ms_and8:
    and [es:di],al
    ret
egc_ms_or8:
    or [es:di],al
    ret
egc_ms_xor8:
    xor [es:di],al
    ret
egc_ms_copy16:
    mov [es:di],ax
    ret
egc_ms_and16:
    and [es:di],ax
    ret
egc_ms_or16:
    or [es:di],ax
    ret
egc_ms_xor16:
    xor [es:di],ax
    ret

egc_ms_copymask:
    mov dx,[es:di]
    xor ax,dx
    and ax,bx
    xor ax,dx
    mov [es:di],ax
    ret
egc_ms_andmask:
    or ax,bx
    and [es:di],ax
    ret
egc_ms_ormask:
    and ax,bx
    or [es:di],ax
    ret
egc_ms_xormask:
    and ax,bx
    xor [es:di],ax
    ret

egc_ms_copy24:
    mov cl,al
    mov dx,[es:di]
    xor ax,dx
    and ax,bx
    xor ax,dx
    mov [es:di],ax
    mov al,cl
    mov ah,[es:di+2]
    xor al,ah
    and al,[ss:bp-16]
    xor al,ah
    mov [es:di+2],al
    ret
egc_ms_and24:
    mov cl,al
    or ax,bx
    and [es:di],ax
    or cl,[ss:bp-16]
    and [es:di+2],cl
    ret
egc_ms_or24:
    mov cl,al
    and ax,bx
    or [es:di],ax
    and cl,[ss:bp-16]
    or [es:di+2],cl
    ret
egc_ms_xor24:
    mov cl,al
    and ax,bx
    xor [es:di],ax
    and cl,[ss:bp-16]
    xor [es:di+2],cl
    ret

 ; Aligned8-pixel COPY glyphs of height8/14. Original text and region wrappers
 ; still choose each source/rectangle. Four plane loads, no VRAM reads or cache.
 ; Each plane chooses constant0/FF, source or inverted source once per glyph.
 ; The ordinary mono selector can also enter here after its stronger setup.
egc_glyph_aligned:
    mov dh,[0124h]
    mov dl,[0126h]
    and dx,0F0Fh
    shl dx,1
    shl dx,1
    shl dx,1
    shl dx,1
    mov si,[ss:bp+10]
    mov ds,[ss:bp+12]
    mov ax,[ss:bp+6]
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[ss:bp+8]
    shl bx,1
%assign MG_BANK 0
%rep 4
    mov di,[cs:egc_rows+bx+MG_BANK*2]
    add di,ax
    mov [ss:bp-46-MG_BANK*2],di
%assign MG_BANK MG_BANK+1
%endrep
    mov ch,[ss:bp+16]
    cmp ch,14
    jne .ordinary_planes
    cmp dx,10B0h
    je .menu_inverse
    cmp dx,0B010h
    je .menu_direct
.ordinary_planes:
    mov word [ss:bp-44],0
.plane:
    mov bx,[ss:bp-44]
    mov es,[cs:egc_reverse_planes+bx]
    test dh,80h
    jz .foreground_zero
    test dl,80h
    jnz .constant_ff
    cmp ch,8
    je .source8
    jmp .source14
.foreground_zero:
    test dl,80h
    jz .constant_zero
    cmp ch,8
    je .inverted8
    jmp .inverted14
.constant_zero:
    xor ax,ax
    jmp .constant
.constant_ff:
    mov al,0FFh
.constant:
    cmp ch,8
    je .constant8
    jmp .constant14

%macro MG_WRITE_ROWS 3
%1:
%assign MG_BANK 0
%if %3
 ; Consecutive source rows occupy different hardware banks. One guarded word
 ; supplies both bytes, retaining exact source bounds even at offsetFFFEh.
%rep 2
    mov di,[ss:bp-46-MG_BANK*2]
    mov bx,[ss:bp-48-MG_BANK*2]
%assign MG_ROW MG_BANK
%rep (%2+3-MG_BANK)/4
    mov ax,[si+MG_ROW]
%if %3=2
    not ax
%endif
    mov [es:di+(MG_ROW/4)*80],al
    mov [es:bx+(MG_ROW/4)*80],ah
%assign MG_ROW MG_ROW+4
%endrep
%assign MG_BANK MG_BANK+2
%endrep
%else
%rep 4
    mov di,[ss:bp-46-MG_BANK*2]
%assign MG_ROW MG_BANK
%rep (%2+3-MG_BANK)/4
    mov [es:di+(MG_ROW/4)*80],al
%assign MG_ROW MG_ROW+4
%endrep
%assign MG_BANK MG_BANK+1
%endrep
%endif
    jmp .next
%endmacro
    MG_WRITE_ROWS .source8,8,1
    MG_WRITE_ROWS .source14,14,1
    MG_WRITE_ROWS .inverted8,8,2
    MG_WRITE_ROWS .inverted14,14,2
    MG_WRITE_ROWS .constant8,8,0
    MG_WRITE_ROWS .constant14,14,0
.next:
    shl dh,1
    shl dl,1
    add word [ss:bp-44],2
    cmp word [ss:bp-44],8
    jb .plane
    EGC_EXIT

 ; Menus use colours1/11 or11/1: blue is constant1, red constant0,
 ; green and intensity are identical. Read/transform source once into the
 ; existing stack frame, then write the identical pair using DS and ES.
 ; No heap/font cache, VRAM reads, extra pixel writes or palette assumptions.
egc_glyph_aligned.menu_inverse:
    call egc_glyph_source_separate
    jc egc_glyph_aligned.ordinary_planes
    mov bx,0FFFFh
    jmp egc_menu_glyph14
egc_glyph_aligned.menu_direct:
    call egc_glyph_source_separate
    jc egc_glyph_aligned.ordinary_planes
    xor bx,bx
egc_menu_glyph14:
%assign MENU_ROW 0
%rep 7
    mov ax,[si+MENU_ROW*2]
    xor ax,bx
    mov [ss:bp-2-MENU_ROW*2],ax
%assign MENU_ROW MENU_ROW+1
%endrep
    mov ax,0A800h
    mov ds,ax
    mov ax,0B800h
    mov es,ax
%assign MENU_BANK 0
%rep 2
    mov di,[ss:bp-46-MENU_BANK*2]
    mov bx,[ss:bp-48-MENU_BANK*2]
%assign MENU_ROW MENU_BANK
%rep (14+3-MENU_BANK)/4
    mov ax,[ss:bp-2-MENU_ROW]
    mov [di+(MENU_ROW/4)*80],al
    mov [bx+(MENU_ROW/4)*80],ah
    mov [es:di+(MENU_ROW/4)*80],al
    mov [es:bx+(MENU_ROW/4)*80],ah
%assign MENU_ROW MENU_ROW+4
%endrep
%assign MENU_BANK MENU_BANK+2
%endrep
    mov ax,0A000h
    mov ds,ax
    mov ax,0B000h
    mov es,ax
    mov ax,00FFh
%assign MENU_BANK 0
%rep 4
    mov di,[ss:bp-46-MENU_BANK*2]
%assign MENU_ROW MENU_BANK
%rep (14+3-MENU_BANK)/4
    mov [di+(MENU_ROW/4)*80],al
    mov [es:di+(MENU_ROW/4)*80],ah
%assign MENU_ROW MENU_ROW+4
%endrep
%assign MENU_BANK MENU_BANK+1
%endrep
    EGC_EXIT

 ; Shifted fully visible8x8/8x14 COPY text. Admission rejects VRAM aliases.
 ; Rotate each source byte once into the existing54-byte stack frame. Planes
 ; then choose source/inverted/constant once; constant planes need one RMW.
egc_glyph_shifted:
    mov dh,[0124h]
    mov dl,[0126h]
    and dx,0F0Fh
    shl dx,1
    shl dx,1
    shl dx,1
    shl dx,1
    mov [ss:bp-40],dx
    mov ax,[ss:bp+6]
    mov cx,ax
    and cx,7
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[ss:bp+8]
    shl bx,1
%assign SG_BANK 0
%rep 4
    mov di,[cs:egc_rows+bx+SG_BANK*2]
    add di,ax
    mov [ss:bp-46-SG_BANK*2],di
%assign SG_BANK SG_BANK+1
%endrep
    mov bx,00FFh
    ror bx,cl
    mov [ss:bp-36],bx
    mov ch,[ss:bp+16]
    mov si,[ss:bp+10]
    mov ds,[ss:bp+12]
    mov di,-2
.rotate:
    xor ax,ax
    lodsb
    ror ax,cl
    mov [ss:bp+di],ax
    sub di,2
    dec ch
    jnz .rotate
    mov dx,[ss:bp-40]
    mov si,bx
    not si
    mov word [ss:bp-44],0
.plane:
    mov bx,[ss:bp-44]
    mov es,[cs:egc_reverse_planes+bx]
    mov bx,[ss:bp-36]
    test dh,80h
    jz .foreground_zero
    test dl,80h
    jnz .constant_one
    cmp word [ss:bp+16],8
    je .source8
    jmp .source14
.foreground_zero:
    test dl,80h
    jz .constant_zero
    cmp word [ss:bp+16],8
    je .inverted8
    jmp .inverted14
.constant_one:
    cmp word [ss:bp+16],8
    je .one8
    jmp .one14
.constant_zero:
    cmp word [ss:bp+16],8
    je .zero8
    jmp .zero14
%macro SG_ROWS 3
%1:
%assign SG_BANK 0
%rep 4
    mov di,[ss:bp-46-SG_BANK*2]
%assign SG_ROW SG_BANK
%rep (%2+3-SG_BANK)/4
%if %3=0
    and [es:di+(SG_ROW/4)*80],si
%elif %3=1
    or [es:di+(SG_ROW/4)*80],bx
%else
    mov ax,[ss:bp-2-SG_ROW*2]
%if %3=3
    xor ax,bx
%endif
    mov cx,[es:di+(SG_ROW/4)*80]
    and cx,si
    or cx,ax
    mov [es:di+(SG_ROW/4)*80],cx
%endif
%assign SG_ROW SG_ROW+4
%endrep
%assign SG_BANK SG_BANK+1
%endrep
    jmp .next
%endmacro
    SG_ROWS .source8,8,2
    SG_ROWS .source14,14,2
    SG_ROWS .inverted8,8,3
    SG_ROWS .inverted14,14,3
    SG_ROWS .one8,8,1
    SG_ROWS .one14,14,1
    SG_ROWS .zero8,8,0
    SG_ROWS .zero14,14,0
.next:
    shl dh,1
    shl dl,1
    add word [ss:bp-44],2
    cmp word [ss:bp-44],8
    jb .plane
    EGC_EXIT

 ; Legacy byte-source ordering is retained for potentially VRAM-aliased input.
 ; Aligned8-pixel COPY glyphs of height8/14. Source data is reread only for
 ; variable planes; constant planes avoid source reads completely. Four ES
 ; loads replace one per row/plane. Bank addresses and coefficients stay fixed.
egc_mono_glyph_aligned:
    mov si,[ss:bp+10]
    mov ds,[ss:bp+12]
    mov ax,[ss:bp+6]
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[ss:bp+8]
    shl bx,1
%assign MG_BANK 0
%rep 4
    mov di,[cs:egc_rows+bx+MG_BANK*2]
    add di,ax
    mov [ss:bp-46-MG_BANK*2],di
%assign MG_BANK MG_BANK+1
%endrep
    mov ch,[ss:bp+16]
    xor bx,bx
.plane:
    mov es,[cs:egc_reverse_planes+bx]
    mov di,bx
    shl di,1
    neg di
    mov dh,[ss:bp+di-26]
    mov dl,[ss:bp+di-28]
    test dh,dh
    jz .constant
    cmp ch,8
    je .variable8
.variable14:
%assign MG_BANK 0
%rep 4
    mov di,[ss:bp-46-MG_BANK*2]
%assign MG_ROW MG_BANK
%rep (14+3-MG_BANK)/4
    mov al,[si+MG_ROW]
    xor al,dl
    mov [es:di+(MG_ROW/4)*80],al
%assign MG_ROW MG_ROW+4
%endrep
%assign MG_BANK MG_BANK+1
%endrep
    jmp .next
.variable8:
%assign MG_BANK 0
%rep 4
    mov di,[ss:bp-46-MG_BANK*2]
%assign MG_ROW MG_BANK
%rep 2
    mov al,[si+MG_ROW]
    xor al,dl
    mov [es:di+(MG_ROW/4)*80],al
%assign MG_ROW MG_ROW+4
%endrep
%assign MG_BANK MG_BANK+1
%endrep
    jmp .next
.constant:
    mov al,dl
    cmp ch,8
    je .constant8
.constant14:
%assign MG_BANK 0
%rep 4
    mov di,[ss:bp-46-MG_BANK*2]
%assign MG_ROW MG_BANK
%rep (14+3-MG_BANK)/4
    mov [es:di+(MG_ROW/4)*80],al
%assign MG_ROW MG_ROW+4
%endrep
%assign MG_BANK MG_BANK+1
%endrep
    jmp .next
.constant8:
%assign MG_BANK 0
%rep 4
    mov di,[ss:bp-46-MG_BANK*2]
    mov [es:di],al
    mov [es:di+80],al
%assign MG_BANK MG_BANK+1
%endrep
.next:
    add bx,2
    cmp bx,8
    jb .plane
    EGC_EXIT

egc_mono_small_code_end:

 ; Cached glyph rows must not overlap the live stack segment. Reject a source
 ; paragraph immediately below it too, covering the maximum14-byte spill.
 ; Inputs above1MiB retain the original path. All registers are preserved.
egc_glyph_source_separate:
    push ax
    push dx
    mov ax,[ss:bp+10]
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    add ax,[ss:bp+12]
    jc .unsafe
    mov dx,ss
    sub ax,dx
    inc ax
    cmp ax,1001h
    jbe .unsafe
    pop dx
    pop ax
    clc
    ret
.unsafe:
    pop dx
    pop ax
    stc
    ret
