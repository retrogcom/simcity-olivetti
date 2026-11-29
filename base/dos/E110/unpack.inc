; Authored bounded decoder for the exact supported packed SimCity input.
; No original executable instructions are run or embedded here.
; Near call: AX=owned image segment (at least4C00h paragraphs), BX=read-only
; DOS file handle, DS=CS. Returns AX=0/CF=0, or AX=1(base),2(I/O),3(format),
; 4(decode)/CF=1. All other registers and FLAGS except CF are preserved.
; Image[0,3B500h) is normalized (load base0); original relocation additions
; are deliberately omitted. Workspaces:3B500h..43500h input,43500h..44500h ring.
; Parent validates exact input/output CRC32 and length.
; E1.10: copy only metadata inside canonical 3B500h image; unused tail omitted.

%macro sc_u_jc 1
    jnc short %%ok
    jmp %1
%%ok:
%endmacro
%macro sc_u_jne 1
    je short %%ok
    jmp %1
%%ok:
%endmacro
%macro sc_u_ja 1
    jbe short %%ok
    jmp %1
%%ok:
%endmacro
%macro sc_u_jb 1
    jae short %%ok
    jmp %1
%%ok:
%endmacro
%macro sc_u_jz 1
    jnz short %%ok
    jmp %1
%%ok:
%endmacro

sc_unpack:
    pushf
    pop word [cs:sc_u_saved_flags]
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    mov [cs:sc_u_image],ax
    mov [cs:sc_u_handle],bx
    push cs
    pop ds
    cld
    cmp ax,100h
    sc_u_jb .base_error
    cmp ax,5400h
    sc_u_ja .base_error
    mov [sc_u_outseg],ax
    add ax,3B50h
    mov [sc_u_packed_seg],ax
    add ax,800h
    mov [sc_u_ring_seg],ax
    mov word [sc_u_stream_lo],0
    mov word [sc_u_stream_hi],0
    mov word [sc_u_block],0
.block:
    mov ax,cs
    mov dx,sc_u_header
    mov cx,4
    call sc_u_stream_read
    sc_u_jc .io_error
    mov bx,[sc_u_block]
    shl bx,1
    mov ax,[sc_u_header]
    cmp ax,[sc_u_packed_sizes+bx]
    sc_u_jne .format_error
    sub ax,4
    mov [sc_u_packed_limit],ax
    mov cx,ax
    mov ax,[sc_u_header+2]
    cmp ax,[sc_u_output_sizes+bx]
    sc_u_jne .format_error
    mov [sc_u_output_count],ax
    mov ax,[sc_u_packed_seg]
    xor dx,dx
    call sc_u_stream_read
    sc_u_jc .io_error
    call sc_u_decode_block
    sc_u_jc .decode_error
    add word [sc_u_outseg],800h
    inc word [sc_u_block]
    cmp word [sc_u_block],6
    jne .block
    cmp word [sc_u_stream_hi],1
    sc_u_jne .format_error
    cmp word [sc_u_stream_lo],0DD41h
    sc_u_jne .format_error
    call sc_u_second_stage
    sc_u_jc .decode_error
    xor ax,ax
    and word [sc_u_saved_flags],0FFFEh
    jmp .return
.base_error:
    mov ax,1
    jmp .failed
.io_error:
    mov ax,2
    jmp .failed
.format_error:
    mov ax,3
    jmp .failed
.decode_error:
    mov ax,4
.failed:
    or word [cs:sc_u_saved_flags],1
.return:
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    push word [cs:sc_u_saved_flags]
    popf
    ret

; Read logical compressed-stream bytes. The source decoder occupies a gap:
; logical[0,E00h) -> file200h; remaining bytes -> file(logical+E40h).
; AX:DX destination, CX length, DS=CS. No destination may wrap a segment.
sc_u_stream_read:
    mov [sc_u_read_seg],ax
    mov [sc_u_read_off],dx
    mov [sc_u_read_left],cx
.loop:
    mov ax,[sc_u_read_left]
    or ax,ax
    jz .good
    mov [sc_u_read_chunk],ax
    mov dx,[sc_u_stream_lo]
    mov cx,[sc_u_stream_hi]
    or cx,cx
    jne .after_gap
    cmp dx,0E00h
    jae .after_gap
    mov ax,0E00h
    sub ax,dx
    cmp ax,[sc_u_read_chunk]
    jae .prefix
    mov [sc_u_read_chunk],ax
.prefix:
    add dx,200h
    adc cx,0
    jmp .seek
.after_gap:
    add dx,0E40h
    adc cx,0
.seek:
    mov bx,[sc_u_handle]
    mov ax,4200h
    int 21h
    jc .bad
    mov dx,[sc_u_read_off]
    mov cx,[sc_u_read_chunk]
    mov ax,[sc_u_read_seg]
    mov ds,ax
    mov ah,3Fh
    int 21h
    push cs
    pop ds
    jc .bad
    cmp ax,[sc_u_read_chunk]
    jne .bad
    add [sc_u_read_off],ax
    jc .bad
    add [sc_u_stream_lo],ax
    adc word [sc_u_stream_hi],0
    sub [sc_u_read_left],ax
    jmp .loop
.good:
    clc
    ret
.bad:
    stc
    ret

; Flags are consumed least-significant bit first. Matches use a4KiB ring;
; its bytes stay unrotated, while each emitted byte is rotated right by1bit.
sc_u_decode_block:
    mov ax,[sc_u_ring_seg]
    mov es,ax
    xor di,di
    mov ax,2020h
    mov cx,2039
    rep stosw
    xor ax,ax
    mov cx,9
    rep stosw
    mov word [sc_u_flag_word],0
    mov ax,[sc_u_outseg]
    mov es,ax
    xor di,di
    mov bp,[sc_u_output_count]
    mov ax,[sc_u_packed_seg]
    mov ds,ax
    xor si,si
    mov bx,0FEEh
.next:
    shr word [cs:sc_u_flag_word],1
    test word [cs:sc_u_flag_word],100h
    jnz .flag_ready
    call sc_u_input_byte
    sc_u_jc .bad
    mov ah,0FFh
    mov [cs:sc_u_flag_word],ax
.flag_ready:
    test word [cs:sc_u_flag_word],1
    jz .match
    call sc_u_input_byte
    sc_u_jc .bad
    mov dl,al
    ror al,1
    stosb
    push ds
    mov ax,[cs:sc_u_ring_seg]
    mov ds,ax
    mov [bx],dl
    pop ds
    inc bx
    and bx,0FFFh
    dec bp
    jz .finished
    jmp .next
.match:
    call sc_u_input_byte
    sc_u_jc .bad
    mov dl,al
    call sc_u_input_byte
    sc_u_jc .bad
    mov cl,dl
    mov ch,al
    shr ch,1
    shr ch,1
    shr ch,1
    shr ch,1
    push si
    mov si,cx
    and ax,15
    add ax,3
    mov cx,ax
    cmp cx,bp
    jbe .match_fits
    pop si
    jmp .bad
.match_fits:
    push ds
    mov ax,[cs:sc_u_ring_seg]
    mov ds,ax
.copy:
    mov al,[si]
    inc si
    and si,0FFFh
    mov [bx],al
    inc bx
    and bx,0FFFh
    ror al,1
    stosb
    dec bp
    loop .copy
    pop ds
    pop si
    or bp,bp
    jz .finished
    jmp .next
.finished:
    cmp si,[cs:sc_u_packed_limit]
    jne .bad
    push cs
    pop ds
    clc
    ret
.bad:
    push cs
    pop ds
    stc
    ret
sc_u_input_byte:
    cmp si,[cs:sc_u_packed_limit]
    jae .bad
    lodsb
    clc
    ret
.bad:
    stc
    ret

; The second layer is backward literal/fill RLE. Preserve the first1830Fh
; bytes already produced by stage1 and copy the input's own packing metadata
; to its observed final location. No relocation additions are applied.
sc_u_second_stage:
    mov ax,[sc_u_image]
    add ax,28FEh
    mov ds,ax
    cmp word [0],14h
    sc_u_jne .bad
    cmp word [2],1FEDh
    sc_u_jne .bad
    cmp word [4],0
    sc_u_jne .bad
    cmp word [6],1BC3h
    sc_u_jne .bad
    cmp word [8],13B8h
    sc_u_jne .bad
    cmp word [0Ah],41AAh
    sc_u_jne .bad
    cmp word [0Ch],3999h
    sc_u_jne .bad
    cmp word [0Eh],1
    sc_u_jne .bad
    mov ax,[cs:sc_u_image]
    add ax,3999h
    mov es,ax
    xor si,si
    xor di,di
    mov cx,1B70h
    rep movsb
    mov ax,[cs:sc_u_image]
    add ax,1000h
    mov [cs:sc_u_min_seg],ax
    add ax,1000h
    mov ds,ax
    add ax,1000h
    mov es,ax
    mov si,8FDFh
    mov di,998Fh
    mov word [cs:sc_u_rle_runs],180
    std
.trim:
    call sc_u_reverse_byte
    sc_u_jc .bad
    cmp al,0FFh
    je .trim
.run:
    mov [cs:sc_u_rle_opcode],al
    and al,0FEh
    cmp al,0B0h
    je .opcode_ok
    cmp al,0B2h
    sc_u_jne .bad
.opcode_ok:
    call sc_u_reverse_byte
    sc_u_jc .bad
    mov ch,al
    call sc_u_reverse_byte
    sc_u_jc .bad
    mov cl,al
    or cx,cx
    sc_u_jz .bad
    test byte [cs:sc_u_rle_opcode],2
    jnz .literal
    call sc_u_reverse_byte
    sc_u_jc .bad
.fill:
    call sc_u_reverse_store
    sc_u_jc .bad
    loop .fill
    jmp .end_run
.literal:
    call sc_u_reverse_byte
    sc_u_jc .bad
    call sc_u_reverse_store
    sc_u_jc .bad
    loop .literal
.end_run:
    dec word [cs:sc_u_rle_runs]
    test byte [cs:sc_u_rle_opcode],1
    jnz .last
    cmp word [cs:sc_u_rle_runs],0
    sc_u_jz .bad
    call sc_u_reverse_byte
    sc_u_jc .bad
    jmp .run
.last:
    cmp word [cs:sc_u_rle_runs],0
    jne .bad
    mov ax,ds
    cmp ax,[cs:sc_u_min_seg]
    jne .bad
    mov ax,es
    cmp ax,[cs:sc_u_min_seg]
    jne .bad
    cmp si,830Eh
    jne .bad
    cmp di,830Eh
    jne .bad
    push cs
    pop ds
    cld
    clc
    ret
.bad:
    push cs
    pop ds
    cld
    stc
    ret

sc_u_reverse_byte:
    mov ax,ds
    cmp ax,[cs:sc_u_min_seg]
    jb .bad
    jne .read
    cmp si,830Fh
    jb .bad
.read:
    lodsb
    cmp si,0FFFFh
    jne .good
    push ax
    mov ax,ds
    sub ax,1000h
    mov ds,ax
    pop ax
.good:
    clc
    ret
.bad:
    stc
    ret
sc_u_reverse_store:
    push ax
    mov ax,es
    cmp ax,[cs:sc_u_min_seg]
    jb .bad
    jne .write
    cmp di,830Fh
    jb .bad
.write:
    pop ax
    stosb
    cmp di,0FFFFh
    jne .good
    push ax
    mov ax,es
    sub ax,1000h
    mov es,ax
    pop ax
.good:
    clc
    ret
.bad:
    pop ax
    stc
    ret
sc_unpack_code_end:
sc_u_saved_flags: dw 0
sc_u_image: dw 0
sc_u_handle: dw 0
sc_u_packed_seg: dw 0
sc_u_ring_seg: dw 0
sc_u_outseg: dw 0
sc_u_block: dw 0
sc_u_stream_lo: dw 0
sc_u_stream_hi: dw 0
sc_u_header: dw 0,0
sc_u_packed_limit: dw 0
sc_u_output_count: dw 0
sc_u_flag_word: dw 0
sc_u_read_seg: dw 0
sc_u_read_off: dw 0
sc_u_read_left: dw 0
sc_u_read_chunk: dw 0
sc_u_min_seg: dw 0
sc_u_rle_runs: dw 0
sc_u_rle_opcode: db 0
sc_u_packed_sizes: dw 4D79h,5556h,53B4h,56E3h,680Eh,27CDh
sc_u_output_sizes: dw 8000h,8000h,8000h,8000h,8000h,2BA3h
sc_unpack_data_end:
