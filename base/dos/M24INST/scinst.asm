; DOS 3.3+, 8086 installer. All game/font inputs are local and read-only.
; No EXEC, TSR, emulator, resident driver or modern runtime is required.
bits 16
cpu 8086
org 100h
[map all]
%define IMAGE_PARAS 5000h
%define CONFIG_SEG 04d91h
%define FONT_SEG 4e00h
%macro FAIL_C 0
    jnc %%ok
    jmp failed
%%ok:
%endmacro
%macro FAIL_NE 0
    je %%ok
    jmp failed
%%ok:
%endmacro
%macro FAIL_A 0
    jbe %%ok
    jmp failed
%%ok:
%endmacro

start:
    cld
    push cs
    pop ds
    push cs
    pop es
    mov ax,cs
    mov ss,ax
    mov sp,0fffeh
    mov bx,1000h
    mov ah,4ah
    int 21h
    jnc .memory_ok
    jmp failed
.memory_ok:
    mov ah,30h
    int 21h
    cmp al,3
    ja .version_ok
    jb .old_dos
    cmp ah,3
    jae .version_ok
.old_dos:
    mov dx,msg_dos
    jmp fail_message
.version_ok:
    call parse_args
    mov dx,msg_intro
    call print
    mov word [phase],msg_inputs
    mov si,recipe_spec
    call verify_spec
    mov si,game_spec
    call verify_spec
    mov si,required_specs
.required:
    mov ax,[si]
    or ax,[si+2]
    jz .required_done
    call verify_spec
    add si,8
.next_name:
    lodsb
    or al,al
    jnz .next_name
    jmp .required
.required_done:
    mov dx,bar_end
    call print
    cmp byte [check_only],0
    jne .allocate
    mov si,collision_names
.check_collision:
    lodsw
    or ax,ax
    jz .allocate
    mov dx,ax
    push si
    mov ax,4300h
    int 21h
    pop si
    jc .absent
    mov dx,msg_exists
    jmp fail_message
.absent:
    cmp ax,2
    je .check_collision
    cmp ax,3
    je .check_collision
    jmp failed
.allocate:
    mov word [phase],msg_memory
    mov bx,IMAGE_PARAS
    mov ah,48h
    int 21h
    jnc .allocated
    jmp failed
.allocated:
    mov [image_seg],ax
    mov es,ax
    xor ax,ax
    xor di,di
    mov dx,5
.clear:
    mov cx,8000h
    rep stosw
    mov bx,es
    add bx,1000h
    mov es,bx
    dec dx
    jnz .clear
    push cs
    pop es
    call prepare_fonts
    mov word [phase],msg_unpack
    mov dx,msg_unpack
    call print
    mov dx,game_spec+8
    mov ax,3d00h
    int 21h
    jnc .game_open
    jmp failed
.game_open:
    mov [game_handle],ax
    mov bx,ax
    mov ax,[image_seg]
    call sc_unpack
    jnc .unpacked
    jmp failed
.unpacked:
    mov bx,[game_handle]
    mov ah,3eh
    int 21h
    jnc .closed_game
    jmp failed
.closed_game:
    mov word [game_handle],0ffffh
    call crc32_init
    mov ax,[image_seg]
    mov dx,3
    mov cx,0b500h
    call hash_span
    call finish_hash
    mov si,normalized_digest
    call require_digest
    ; Remove decoder workspace and initialize retained padding/config workspace.
    mov ax,[image_seg]
    add ax,3b50h
    mov es,ax
    xor ax,ax
    xor di,di
    mov cx,8000h
    rep stosw
    mov ax,es
    add ax,1000h
    mov es,ax
    xor ax,ax
    mov cx,0580h
    rep stosw
    push cs
    pop es
    mov word [phase],msg_patch
    mov dx,msg_patch
    call print
    mov dx,recipe_spec+8
    mov ax,3d00h
    int 21h
    jnc .recipe_open
    jmp failed
.recipe_open:
    mov [recipe_handle],ax
    mov bx,ax
    xor cx,cx
    mov dx,24+MZ_HEADER_BYTES
    mov ax,4200h
    int 21h
    jnc .recipe_seek
    jmp failed
.recipe_seek:
    mov word [ops_left],RECIPE_OPS
.patch_loop:
    mov dx,record
    mov cx,7
    call read_recipe
    cmp word [record+1],15
    jbe .offset_ok
    jmp failed
.offset_ok:
    mov ax,[record+3]
    cmp ax,((RAW_BYTES-1) >> 4)
    jbe .segment_ok
    jmp failed
.segment_ok:
    mov bx,[record+1]
    mov cx,[record+5]
    mov dx,RAW_BYTES >> 16
    mov bp,RAW_BYTES & 65535
    call bounded_range
    FAIL_C
    mov ax,[record+3]
    add ax,[image_seg]
    mov es,ax
    mov di,[record+1]
    mov cx,[record+5]
    or cx,cx
    jnz .length_nonzero
    jmp failed
.length_nonzero:
    cmp cx,8000h
    jbe .length_ok
    jmp failed
.length_ok:
    cmp byte [record],1
    je .literal
    cmp byte [record],2
    je .copy
    cmp byte [record],3
    je .font
    jmp failed
.literal:
    push ds
    push es
    pop ds
    mov dx,di
    call read_recipe
    pop ds
    jmp .patch_next
.copy:
    mov dx,copy_record
    mov cx,4
    call read_recipe
    mov ax,[copy_record+2]
    mov bx,[copy_record]
    cmp bx,15
    FAIL_A
    mov cx,[record+5]
    mov dx,3
    mov bp,0b500h
    call bounded_range
    FAIL_C
    mov ax,[copy_record+2]
    add ax,[image_seg]
    mov si,[copy_record]
    mov cx,[record+5]
    push ds
    mov ds,ax
    rep movsb
    pop ds
    jmp .patch_next
.font:
    mov dx,font_index
    mov cx,1
    call read_recipe
    mov cx,[record+5]
    call load_font
.patch_next:
    push cs
    pop es
    dec word [ops_left]
    jz .patch_done
    jmp .patch_loop
.patch_done:
    ; /C validates the completed in-memory executable without creating a file.
    ; Installation instead verifies the complete temporary EXE after writing,
    ; before any rename publishes it. Avoid hashing the same output twice.
    cmp byte [check_only],0
    je .ram_verified
    mov dx,bar_verify
    call print
    call read_mz_header
    call crc32_init
    mov si,io_buffer
    mov cx,MZ_HEADER_BYTES
    call crc32_update
    mov ax,[image_seg]
    mov dx,RAW_BYTES >> 16
    mov cx,RAW_BYTES & 65535
    call hash_span
    call finish_hash
    call select_output_digest
    call require_digest
.ram_verified:
    call prepare_config
    cmp byte [check_only],0
    je .write
    mov dx,msg_checked
    jmp success
.write:
    mov word [phase],msg_write
    mov dx,msg_write
    call print
    mov dx,tmp_exe
    mov ax,1
    call create_owned
    call read_mz_header
    mov dx,io_buffer
    mov cx,MZ_HEADER_BYTES
    call write_exact
    mov ax,[image_seg]
    mov dx,RAW_BYTES >> 16
    mov cx,RAW_BYTES & 65535
    call write_span
    call close_output
    mov dx,tmp_exe
    call file_hash
    jnc .exe_hash
    jmp failed
.exe_hash:
    cmp word [file_length],(MZ_HEADER_BYTES+RAW_BYTES) & 65535
    FAIL_NE
    cmp word [file_length+2],(MZ_HEADER_BYTES+RAW_BYTES) >> 16
    FAIL_NE
    call select_output_digest
    call require_digest
    mov dx,tmp_cfg
    mov ax,2
    call create_owned
    push ds
    mov ax,[image_seg]
    add ax,CONFIG_SEG
    mov ds,ax
    xor dx,dx
    mov cx,[cs:config_length]
    call write_exact
    pop ds
    call close_output
    mov dx,tmp_cfg
    call file_hash
    jnc .cfg_hash
    jmp failed
.cfg_hash:
    mov ax,[config_length]
    cmp [file_length],ax
    FAIL_NE
    cmp word [file_length+2],0
    FAIL_NE
    mov si,config_digest
    call require_digest
    mov dx,tmp_flag
    mov ax,4
    call create_owned
    mov dx,egc_choice
    mov cx,3
    call write_exact
    call close_output
    mov dx,tmp_flag
    call file_hash
    jnc .flag_hash
    jmp failed
.flag_hash:
    cmp word [file_length],3
    FAIL_NE
    cmp word [file_length+2],0
    FAIL_NE
    mov si,flag_digest
    call require_digest
    mov dx,tmp_exe
    mov di,out_exe
    call rename_new
    and word [owned],0fffeh
    or word [owned],8
    mov dx,tmp_cfg
    mov di,out_cfg
    call rename_new
    and word [owned],0fffdh
    or word [owned],16
    mov dx,tmp_flag
    mov di,out_flag
    call rename_new
    mov word [owned],0
    mov dx,msg_done
success:
    call print
    call cleanup_handles
    xor al,al
    jmp exit_dos

 ; Optional /C validates only; /F uses the raw font pair; otherwise find CPI.
parse_args:
    xor cx,cx
    mov cl,[80h]
    mov si,81h
.skip:
    jcxz .done
    cmp byte [si],' '
    jne .token
    inc si
    dec cx
    jmp .skip
.token:
    cmp byte [si],'/'
    jne .path
    cmp cx,2
    jb .bad
    inc si
    lodsb
    sub cx,2
    and al,0dfh
    cmp al,'C'
    jne .raw
    mov byte [check_only],1
    jmp .flag_done
.raw:
    cmp al,'F'
    jne .bad
    mov byte [raw_fonts],1
.flag_done:
    jcxz .done
    cmp byte [si],' '
    jne .bad
    jmp .skip
.path:
    cmp byte [raw_fonts],0
    jne .bad
    mov byte [explicit_cpi],1
    mov di,cpi_path
    mov bx,127
.path_char:
    jcxz .path_done
    lodsb
    dec cx
    cmp al,' '
    je .trailing
    cmp al,9
    je .bad
    or bx,bx
    jz .bad
    stosb
    dec bx
    jmp .path_char
.trailing:
    jcxz .path_done
    lodsb
    dec cx
    cmp al,' '
    jne .bad
    jmp .trailing
.path_done:
    xor al,al
    stosb
.done:
    ret
.bad:
    mov dx,msg_usage
    jmp fail_message

; Verify a specification {length32,crc32,ASCIIZ name}; preserve SI.
verify_spec:
    push si
    lea dx,[si+8]
    call file_hash
    jnc .read
    jmp failed
.read:
    mov ax,[file_length]
    cmp ax,[si]
    jne .bad
    mov ax,[file_length+2]
    cmp ax,[si+2]
    jne .bad
    add si,4
    call require_digest
    mov dl,'#'
    mov ah,2
    int 21h
    pop si
    ret
.bad:
    jmp failed

; Read-only streaming CRC-32 (accidental corruption/version detection). Returns CF; global digest/file_length.
file_hash:
    push si
    mov ax,3d00h
    int 21h
    jc .error
    mov [hash_handle],ax
    mov word [file_length],0
    mov word [file_length+2],0
    call crc32_init
.loop:
    mov bx,[hash_handle]
    mov ah,3fh
    mov dx,io_buffer
    mov cx,8000h
    int 21h
    jc .close_error
    or ax,ax
    jz .end
    add [file_length],ax
    adc word [file_length+2],0
    mov cx,ax
    mov si,io_buffer
    call crc32_update
    jc .close_error
    jmp .loop
.end:
    mov bx,[hash_handle]
    mov ah,3eh
    int 21h
    jc .error
    mov word [hash_handle],0ffffh
    call finish_hash
    pop si
    clc
    ret
.close_error:
    mov bx,[hash_handle]
    mov ah,3eh
    int 21h
    jc .error
    mov word [hash_handle],0ffffh
.error:
    pop si
    stc
    ret

finish_hash:
    push es
    push cs
    pop es
    mov di,digest
    call crc32_final
    pop es
    FAIL_C
    ret
require_digest:
    push si
    push di
    push es
    push cs
    pop es
    mov di,digest
    mov cx,4
    repe cmpsb
    pop es
    pop di
    pop si
    FAIL_NE
    ret

; Append DX:CX bytes from paragraph AX to current hash.
hash_span:
    push ds
    mov [span_seg],ax
    mov [span_left],cx
    mov [span_left+2],dx
.loop:
    mov cx,[cs:span_left]
    cmp word [cs:span_left+2],0
    jne .full
    or cx,cx
    jz .done
    cmp cx,8000h
    jbe .chunk
.full:
    mov cx,8000h
.chunk:
    mov ax,[cs:span_seg]
    mov ds,ax
    xor si,si
    call crc32_update
    FAIL_C
    sub [cs:span_left],cx
    sbb word [cs:span_left+2],0
    add word [cs:span_seg],800h
    jmp .loop
.done:
    pop ds
    ret

; AX paragraph, BX offset, CX bytes; require end <= DX:BP, no wrap.
bounded_range:
    push si
    push cx
    mov si,ax
    mov cl,12
    shr si,cl
    mov cl,4
    shl ax,cl
    pop cx
    add ax,bx
    adc si,0
    add ax,cx
    adc si,0
    cmp si,dx
    ja .bad
    jb .good
    cmp ax,bp
    ja .bad
.good:
    pop si
    clc
    ret
.bad:
    pop si
    stc
    ret

read_recipe:
    mov bx,[cs:recipe_handle]
    mov ah,3fh
    int 21h
    FAIL_C
    cmp ax,cx
    FAIL_NE
    ret
read_mz_header:
    mov bx,[recipe_handle]
    xor cx,cx
    mov dx,24
    mov ax,4200h
    int 21h
    FAIL_C
    mov dx,io_buffer
    mov cx,MZ_HEADER_BYTES
    call read_recipe
    ret

; Fonts are verified as one complete variant before decompression.
prepare_fonts:
    mov word [phase],msg_fonts
    cmp byte [raw_fonts],0
    jne .raw
    cmp byte [explicit_cpi],0
    jne .explicit
    call fontpath_first
.search:
    jc .prompt
    call try_cpi
    jnc .done
    call fontpath_next
    jmp .search
.explicit:
    call try_cpi
    jnc .done
.prompt:
    mov dx,msg_font_prompt
    call print
    mov dx,cpi_line
    mov ah,0ah
    int 21h
    xor cx,cx
    mov cl,[cpi_line+1]
    or cx,cx
    jnz .answer
    mov dx,msg_fonts
    jmp fail_message
.answer:
    mov si,cpi_line+2
    mov di,cpi_path
    push cs
    pop es
    rep movsb
    xor al,al
    stosb
    call try_cpi
    jnc .done
    mov dx,msg_bad_cpi
    call print
    jmp .prompt
.raw:
    mov dx,font_spec_0+8
    xor di,di
    mov cx,2048
    call read_raw_font
    mov dx,font_spec_1+8
    mov di,2048
    mov cx,3584
    call read_raw_font
    call match_font_pair
    FAIL_C
.done:
    push cs
    pop es
    ret

; Validate a bounded CPI and its complete supported pair. CF permits PATH retry.
try_cpi:
    mov dx,cpi_path
    mov ax,3d00h
    int 21h
    jc .bad
    mov [hash_handle],ax
    mov bx,ax
    xor cx,cx
    xor dx,dx
    mov ax,4202h
    int 21h
    jc .close_bad
    call cpi_find_fonts
    jc .close_bad
    mov dx,[cs:cpi_font8_offset]
    mov cx,[cs:cpi_font8_offset+2]
    xor di,di
    mov bp,2048
    call read_cpi_font
    jc .close_bad
    mov dx,[cs:cpi_font14_offset]
    mov cx,[cs:cpi_font14_offset+2]
    mov di,2048
    mov bp,3584
    call read_cpi_font
    jc .close_bad
    call close_hash
    call match_font_pair
    ret
.close_bad:
    call close_hash
.bad:
    stc
    ret
read_cpi_font:
    mov bx,[hash_handle]
    mov ax,4200h
    int 21h
    jc .done
    push ds
    mov ax,[image_seg]
    add ax,FONT_SEG
    mov ds,ax
    mov dx,di
    mov cx,bp
    mov ah,3fh
    int 21h
    pop ds
    jc .done
    cmp ax,bp
    jne .bad
    clc
.done:
    ret
.bad:
    stc
    ret
read_raw_font:
    push cx
    mov ax,3d00h
    int 21h
    FAIL_C
    mov [hash_handle],ax
    mov bx,ax
    pop cx
    push ds
    mov ax,[image_seg]
    add ax,FONT_SEG
    mov ds,ax
    mov dx,di
    mov ah,3fh
    int 21h
    pop ds
    FAIL_C
    cmp ax,cx
    FAIL_NE
    mov bx,[hash_handle]
    mov dx,io_buffer
    mov cx,1
    mov ah,3fh
    int 21h
    FAIL_C
    or ax,ax
    FAIL_NE
    call close_hash
    ret
close_hash:
    mov bx,[hash_handle]
    mov ah,3eh
    int 21h
    FAIL_C
    mov word [hash_handle],0ffffh
    ret
match_font_pair:
    call crc32_init
    push ds
    mov ax,[image_seg]
    add ax,FONT_SEG
    mov ds,ax
    xor si,si
    mov cx,2048
    call crc32_update
    pop ds
    FAIL_C
    call finish_hash
    mov si,variant_font_digests
    call compare_digest
    jz .first
    mov si,variant_font_digests+8
    call compare_digest
    jne .bad
    mov byte [font_variant],1
    jmp .second_font
.first:
    mov byte [font_variant],0
.second_font:
    call crc32_init
    push ds
    mov ax,[image_seg]
    add ax,FONT_SEG
    mov ds,ax
    mov si,2048
    mov cx,3584
    call crc32_update
    pop ds
    FAIL_C
    call finish_hash
    mov si,variant_font_digests+4
    cmp byte [font_variant],0
    je .compare
    add si,8
.compare:
    call compare_digest
    jne .bad
    clc
    ret
.bad:
    mov byte [font_variant],255
    stc
    ret
compare_digest:
    push si
    push di
    push es
    push cs
    pop es
    mov di,digest
    mov cx,4
    repe cmpsb
    pop es
    pop di
    pop si
    ret
select_output_digest:
    mov si,output_digests
    cmp byte [font_variant],0
    je .done
    add si,4
.done:
    ret

; Copy the prevalidated font to its patch destination ES:DI, CX exact length.
load_font:
    xor si,si
    cmp byte [font_index],0
    jne .font14
    cmp cx,2048
    FAIL_NE
    jmp .copy
.font14:
    cmp byte [font_index],1
    FAIL_NE
    cmp cx,3584
    FAIL_NE
    mov si,2048
.copy:
    push ds
    mov ax,[image_seg]
    add ax,FONT_SEG
    mov ds,ax
    rep movsb
    pop ds
    ret

prepare_config:
    mov word [phase],msg_config
    mov dx,stock_cfg
    mov ax,3d00h
    int 21h
    FAIL_C
    mov [hash_handle],ax
    mov bx,ax
    mov dx,io_buffer
    mov cx,4097
    mov ah,3fh
    int 21h
    FAIL_C
    cmp ax,4096
    FAIL_A
    mov [config_input_length],ax
    mov bx,[hash_handle]
    mov ah,3eh
    int 21h
    FAIL_C
    mov word [hash_handle],0ffffh
    mov ax,[image_seg]
    add ax,CONFIG_SEG
    mov es,ax
    xor di,di
    mov si,io_buffer
    mov cx,[config_input_length]
    call cfg_normalize
    FAIL_C
    mov [config_length],bx
    call crc32_init
    push ds
    push es
    pop ds
    xor si,si
    mov cx,bx
    call crc32_update
    pop ds
    FAIL_C
    push cs
    pop es
    mov di,config_digest
    call crc32_final
    FAIL_C
    call crc32_init
    mov si,egc_choice
    mov cx,3
    call crc32_update
    mov di,flag_digest
    call crc32_final
    FAIL_C
    ret

create_owned:
    push ax
    xor cx,cx
    mov ah,5bh
    int 21h
    FAIL_C
    mov [output_handle],ax
    pop ax
    or [owned],ax
    ret
write_exact:
    mov bx,[cs:output_handle]
    mov ah,40h
    int 21h
    FAIL_C
    cmp ax,cx
    FAIL_NE
    ret
write_span:
    push ds
    mov [span_seg],ax
    mov [span_left],cx
    mov [span_left+2],dx
.loop:
    mov cx,[cs:span_left]
    cmp word [cs:span_left+2],0
    jne .full
    or cx,cx
    jz .done
    cmp cx,8000h
    jbe .chunk
.full:
    mov cx,8000h
.chunk:
    mov ax,[cs:span_seg]
    mov ds,ax
    xor dx,dx
    call write_exact
    sub [cs:span_left],cx
    sbb word [cs:span_left+2],0
    add word [cs:span_seg],800h
    jmp .loop
.done:
    pop ds
    ret
close_output:
    mov bx,[output_handle]
    mov ah,3eh
    int 21h
    FAIL_C
    mov word [output_handle],0ffffh
    ret
rename_new:
    push cs
    pop es
    mov ah,56h
    int 21h
    FAIL_C
    ret

failed:
    push cs
    pop ds
    mov dx,[phase]
fail_message:
    push cs
    pop ds
    mov sp,0fffeh
    push dx
    mov dx,msg_error
    call print
    pop dx
    call print
    call cleanup_handles
    mov si,cleanup_names
    mov bx,1
.loop:
    lodsw
    mov dx,ax
    test [owned],bx
    jz .next
    push bx
    push si
    mov ah,41h
    int 21h
    pop si
    pop bx
.next:
    shl bx,1
    cmp bx,64
    jb .loop
    mov al,1
exit_dos:
    mov ah,4ch
    int 21h
cleanup_handles:
    mov si,handle_start
.loop:
    lodsw
    cmp ax,0ffffh
    je .next
    mov bx,ax
    mov ah,3eh
    int 21h
.next:
    cmp si,handle_end
    jb .loop
    mov ax,[image_seg]
    or ax,ax
    jz .done
    mov es,ax
    mov ah,49h
    int 21h
    push cs
    pop es
.done:
    ret
print:
    mov ah,9
    int 21h
    ret

%include "crc32.inc"
%include "unpack.inc"
%include "config.inc"
%include "cpi.inc"
%include "fontpath.inc"
code_end:
%include "metadata.inc"
phase dw msg_inputs
image_seg dw 0
handle_start:
recipe_handle dw 0ffffh
game_handle dw 0ffffh
hash_handle dw 0ffffh
output_handle dw 0ffffh
handle_end:
owned dw 0
check_only db 0
raw_fonts db 0
explicit_cpi db 0
font_variant db 255
cpi_line db 127,0
times 128 db 0
ops_left dw 0
record times 7 db 0
copy_record times 4 db 0
font_index db 0
font_dest_seg dw 0
font_dest_off dw 0
font_size dw 0
font_spec dw 0
span_seg dw 0
span_left dd 0
file_length dd 0
config_input_length dw 0
config_length dw 0
digest times 4 db 0
config_digest times 4 db 0
flag_digest times 4 db 0
cpi_path db 'EGA.CPI',0
times 120 db 0
stock_cfg db 'SIMCITY.CFG',0
out_exe db 'SCEGC.EXE',0
out_cfg db 'SCEGC.CFG',0
out_flag db 'SCVIDEO.CFG',0
tmp_exe db 'SCEG$EX.TMP',0
tmp_cfg db 'SCEG$CF.TMP',0
tmp_flag db 'SCEG$VD.TMP',0
egc_choice db 'E',13,10
collision_names dw tmp_exe,tmp_cfg,tmp_flag,out_exe,out_cfg,out_flag,0
cleanup_names dw tmp_exe,tmp_cfg,tmp_flag,out_exe,out_cfg,out_flag
bar_verify db '[###.] Verifying the completed executable...',13,10,'$'
bar_end db ']',13,10,'$'
msg_intro db 'SimCity M24 colour DOS installer - original files are preserved.',13,10,'[....] Checking files [','$'
msg_inputs db 'Input missing, unsupported, damaged, or unreadable.',13,10,'$'
msg_dos db 'DOS 3.3 or newer is required.',13,10,'$'
msg_memory db 'Not enough conventional memory (about 384 KB required).',13,10,'$'
msg_unpack db '[#...] Unpacking the supported executable...',13,10,'$'
msg_patch db '[##..] Applying the EGC renderer and fonts...',13,10,'$'
msg_config db 'SIMCITY.CFG is invalid or cannot be read.',13,10,'$'
msg_write db '[###.] Writing and verifying the new files...',13,10,'$'
msg_fonts db 'Provide matching SCFONT8.FNT and SCFONT14.FNT, or a supported EGA.CPI.',13,10,'$'
msg_exists db 'EGC output or temporary files already exist; nothing was replaced.',13,10,'$'
msg_usage db 'Usage: M24INST [/C] [path-to-EGA.CPI] or SCINST [/C] /F',13,10,'$'
msg_font_prompt db 'Path to EGA.CPI (blank cancels): $'
msg_bad_cpi db 13,10,'Unsupported or unreadable CPI/font pair. Try another file.',13,10,'$'
msg_error db 13,10,'Installation failed: $'
msg_done db '[####] Installed. Run PLAY to play, SETVIDEO to select the renderer.',13,10,'$'
msg_checked db '[####] Verified successfully. No files were written.',13,10,'$'
align 16
io_buffer times 32768 db 0
image_end: