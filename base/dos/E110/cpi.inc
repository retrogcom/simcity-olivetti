; Bounded native-DOS FONT-format CPI directory reader, 8086 and later.
; Near cpi_find_fonts: BX = open read-only DOS handle, DX:AX = file length.
; Success CF=0: CS:cpi_font8_offset / cpi_font14_offset are absolute DWORD
; offsets of complete CP437 EGA 256-character 8x8/8x14 font bitmaps.
; Failure CF=1: both offsets are zero. All GPRs, DS/ES, IF/DF preserved.
; File position is changed. No close/write/allocation. Non-reentrant CS state.
; Recognizes standard uncompressed FONT only, pointer count/type1, exact28B
; codepage headers, version1, screen device EGA, width8/256chars. FONT.NT,
; DRFONT, ambiguous duplicate targets, cycles and unsupported layouts fail.
; It checks structure/bounds, not font identity; caller hashes both payloads
; and accepts only a declared matching pair before publishing an executable.

%macro CPI_FAIL_IF 1
    j%1 %%bad
    jmp short %%ok
%%bad:
    jmp cpi_failure
%%ok:
%endmacro

cpi_find_fonts:
    pushf
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    mov [cs:cpi_handle],bx
    mov [cs:cpi_file_length],ax
    mov [cs:cpi_file_length+2],dx
    xor ax,ax
    mov [cs:cpi_font8_offset],ax
    mov [cs:cpi_font8_offset+2],ax
    mov [cs:cpi_font14_offset],ax
    mov [cs:cpi_font14_offset+2],ax
    mov [cs:cpi_seen_page],ax
    mov [cs:cpi_seen_fonts],ax
    xor dx,dx
    mov cx,23
    call cpi_read_header
    CPI_FAIL_IF c
    cmp word [cs:cpi_header],046FFh
    CPI_FAIL_IF ne
    cmp word [cs:cpi_header+2],04E4Fh
    CPI_FAIL_IF ne
    cmp word [cs:cpi_header+4],02054h
    CPI_FAIL_IF ne
    cmp word [cs:cpi_header+6],02020h
    CPI_FAIL_IF ne
    mov ax,[cs:cpi_header+8]
    or ax,[cs:cpi_header+10]
    or ax,[cs:cpi_header+12]
    or ax,[cs:cpi_header+14]
    CPI_FAIL_IF nz
    cmp word [cs:cpi_header+16],1
    CPI_FAIL_IF ne
    cmp byte [cs:cpi_header+18],1
    CPI_FAIL_IF ne
    mov ax,[cs:cpi_header+19]
    mov dx,[cs:cpi_header+21]
    or dx,dx
    jnz .fih_after_header
    cmp ax,23
    CPI_FAIL_IF b
.fih_after_header:
    mov [cs:cpi_entry],ax
    mov [cs:cpi_entry+2],dx
    mov cx,2
    call cpi_read_header
    CPI_FAIL_IF c
    mov ax,[cs:cpi_header]
    or ax,ax
    CPI_FAIL_IF z
    cmp ax,64
    CPI_FAIL_IF a
    mov [cs:cpi_pages_left],ax
    add word [cs:cpi_entry],2
    adc word [cs:cpi_entry+2],0
    CPI_FAIL_IF c
.page:
    mov ax,[cs:cpi_entry]
    mov dx,[cs:cpi_entry+2]
    mov cx,28
    call cpi_read_header
    CPI_FAIL_IF c
    cmp word [cs:cpi_header],28
    CPI_FAIL_IF ne
    mov ax,[cs:cpi_header+2]
    mov dx,[cs:cpi_header+4]
    mov [cs:cpi_next],ax
    mov [cs:cpi_next+2],dx
    cmp word [cs:cpi_header+6],1
    jne .other_page
    cmp word [cs:cpi_header+16],437
    jne .other_page
    cmp word [cs:cpi_header+8],04745h
    jne .other_page
    cmp word [cs:cpi_header+10],02041h
    jne .other_page
    cmp word [cs:cpi_header+12],02020h
    jne .other_page
    cmp word [cs:cpi_header+14],02020h
    je .target_page
.other_page:
    jmp .next_page
.target_page:
    cmp word [cs:cpi_seen_page],0
    CPI_FAIL_IF ne
    inc word [cs:cpi_seen_page]
    mov ax,[cs:cpi_entry]
    mov dx,[cs:cpi_entry+2]
    add ax,28
    adc dx,0
    CPI_FAIL_IF c
    cmp [cs:cpi_header+26],dx
    CPI_FAIL_IF b
    ja .info_ordered
    cmp [cs:cpi_header+24],ax
    CPI_FAIL_IF b
.info_ordered:
    mov ax,[cs:cpi_header+24]
    mov dx,[cs:cpi_header+26]
    mov [cs:cpi_font_pos],ax
    mov [cs:cpi_font_pos+2],dx
    mov cx,6
    call cpi_read_header
    CPI_FAIL_IF c
    cmp word [cs:cpi_header],1
    CPI_FAIL_IF ne
    mov ax,[cs:cpi_header+2]
    or ax,ax
    CPI_FAIL_IF z
    cmp ax,16
    CPI_FAIL_IF a
    mov [cs:cpi_fonts_left],ax
    mov ax,[cs:cpi_font_pos]
    mov dx,[cs:cpi_font_pos+2]
    add ax,6
    adc dx,0
    CPI_FAIL_IF c
    mov [cs:cpi_font_pos],ax
    mov [cs:cpi_font_pos+2],dx
    add ax,[cs:cpi_header+4]
    adc dx,0
    CPI_FAIL_IF c
    mov [cs:cpi_body_end],ax
    mov [cs:cpi_body_end+2],dx
    call cpi_check_end
    CPI_FAIL_IF c
.font:
    mov ax,[cs:cpi_font_pos]
    mov dx,[cs:cpi_font_pos+2]
    add ax,6
    adc dx,0
    CPI_FAIL_IF c
    cmp dx,[cs:cpi_body_end+2]
    CPI_FAIL_IF a
    jb .font_header_inside
    cmp ax,[cs:cpi_body_end]
    CPI_FAIL_IF a
.font_header_inside:
    mov ax,[cs:cpi_font_pos]
    mov dx,[cs:cpi_font_pos+2]
    mov cx,6
    call cpi_read_header
    CPI_FAIL_IF c
    cmp byte [cs:cpi_header+1],8
    CPI_FAIL_IF ne
    cmp word [cs:cpi_header+2],0
    CPI_FAIL_IF ne
    cmp word [cs:cpi_header+4],256
    CPI_FAIL_IF ne
    mov al,[cs:cpi_header]
    or al,al
    CPI_FAIL_IF z
    mov [cs:cpi_height],al
    mov ax,[cs:cpi_font_pos]
    mov dx,[cs:cpi_font_pos+2]
    add ax,6
    adc dx,0
    CPI_FAIL_IF c
    mov [cs:cpi_payload],ax
    mov [cs:cpi_payload+2],dx
    xor bx,bx
    mov bh,[cs:cpi_height]       ; 256 * height (width8, 256 characters)
    add ax,bx
    adc dx,0
    CPI_FAIL_IF c
    cmp dx,[cs:cpi_body_end+2]
    CPI_FAIL_IF a
    jb .font_inside
    cmp ax,[cs:cpi_body_end]
    CPI_FAIL_IF a
.font_inside:
    mov [cs:cpi_font_pos],ax
    mov [cs:cpi_font_pos+2],dx
    cmp byte [cs:cpi_height],8
    jne .maybe14
    test word [cs:cpi_seen_fonts],1
    CPI_FAIL_IF nz
    or word [cs:cpi_seen_fonts],1
    mov si,cpi_font8_offset
    jmp .save_font
.maybe14:
    cmp byte [cs:cpi_height],14
    jne .font_done
    test word [cs:cpi_seen_fonts],2
    CPI_FAIL_IF nz
    or word [cs:cpi_seen_fonts],2
    mov si,cpi_font14_offset
.save_font:
    mov ax,[cs:cpi_payload]
    mov dx,[cs:cpi_payload+2]
    mov [cs:si],ax
    mov [cs:si+2],dx
.font_done:
    dec word [cs:cpi_fonts_left]
    jz .fonts_complete
    jmp .font
.fonts_complete:
    mov ax,[cs:cpi_font_pos]
    mov dx,[cs:cpi_font_pos+2]
    cmp ax,[cs:cpi_body_end]
    CPI_FAIL_IF ne
    cmp dx,[cs:cpi_body_end+2]
    CPI_FAIL_IF ne
    cmp word [cs:cpi_seen_fonts],3
    CPI_FAIL_IF ne
    cmp word [cs:cpi_pages_left],1
    je .next_page
    cmp [cs:cpi_next+2],dx
    CPI_FAIL_IF b
    ja .next_page
    cmp [cs:cpi_next],ax
    CPI_FAIL_IF b
.next_page:
    dec word [cs:cpi_pages_left]
    jz .complete
    mov ax,[cs:cpi_entry]
    mov dx,[cs:cpi_entry+2]
    add ax,28
    adc dx,0
    CPI_FAIL_IF c
    cmp [cs:cpi_next+2],dx
    CPI_FAIL_IF b
    ja .next_ordered
    cmp [cs:cpi_next],ax
    CPI_FAIL_IF b
.next_ordered:
    mov ax,[cs:cpi_next]
    mov dx,[cs:cpi_next+2]
    mov [cs:cpi_entry],ax
    mov [cs:cpi_entry+2],dx
    jmp .page
.complete:
    cmp word [cs:cpi_seen_page],1
    CPI_FAIL_IF ne
    cmp word [cs:cpi_seen_fonts],3
    CPI_FAIL_IF ne
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    popf
    clc
    ret

cpi_failure:
    xor ax,ax
    mov [cs:cpi_font8_offset],ax
    mov [cs:cpi_font8_offset+2],ax
    mov [cs:cpi_font14_offset],ax
    mov [cs:cpi_font14_offset+2],ax
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    popf
    stc
    ret

; CF=0 iff unsigned DX:AX endpoint <= file length. GPRs unchanged.
cpi_check_end:
    cmp dx,[cs:cpi_file_length+2]
    ja .bad
    jb .ok
    cmp ax,[cs:cpi_file_length]
    ja .bad
.ok:
    clc
    ret
.bad:
    stc
    ret

; Internal bounded header read. DX:AX offset, CX1..28. Clobbers GPRs/DS.
; Reject overflow/beyond EOF before any DOS seek/read. Read exactly CX bytes.
cpi_read_header:
    mov [cs:cpi_io_offset],ax
    mov [cs:cpi_io_offset+2],dx
    mov [cs:cpi_io_count],cx
    or cx,cx
    jz .bad
    cmp cx,28
    ja .bad
    add ax,cx
    adc dx,0
    jc .bad
    call cpi_check_end
    jc .bad
    mov bx,[cs:cpi_handle]
    mov cx,[cs:cpi_io_offset+2]
    mov dx,[cs:cpi_io_offset]
    mov ax,4200h
    int 21h
    jc .bad
    cmp ax,[cs:cpi_io_offset]
    jne .bad
    cmp dx,[cs:cpi_io_offset+2]
    jne .bad
    push cs
    pop ds
    mov dx,cpi_header
    mov cx,[cs:cpi_io_count]
    mov bx,[cs:cpi_handle]
    mov ax,3F00h
    int 21h
    jc .bad
    cmp ax,[cs:cpi_io_count]
    jne .bad
    clc
    ret
.bad:
    stc
    ret
cpi_code_end:

align 2, db 0
cpi_state_begin:
cpi_font8_offset: dd 0
cpi_font14_offset: dd 0
cpi_handle: dw 0
cpi_file_length: dd 0
cpi_entry: dd 0
cpi_next: dd 0
cpi_font_pos: dd 0
cpi_body_end: dd 0
cpi_payload: dd 0
cpi_pages_left: dw 0
cpi_fonts_left: dw 0
cpi_seen_page: dw 0
cpi_seen_fonts: dw 0
cpi_io_offset: dd 0
cpi_io_count: dw 0
cpi_height: db 0
cpi_header: times 28 db 0
cpi_state_end:
; CPI_FAIL_IF is private to this include.
