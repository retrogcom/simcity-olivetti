; Streaming IEEE CRC-32 (reflected EDB88320h), for 8086 and later.
; Accumulator starts FFFFFFFFh; final output complements it, little-endian.
; Near crc32_init, crc32_update(DS:SI,CX), crc32_final(ES:DI).
; Update accepts an exact segment end and rejects wrapping input. Final writes
; four bytes, rejecting DI > FFFCh. Rejected calls do not change state/output.
; All GPRs/DS/ES and IF/DF are preserved. CF=0 success, CF=1 bounds error.
; One non-reentrant four-byte CS context, one authored 1024-byte lookup table.
; Caller-owned buffers must not overlap this module or the live stack.
; CRC-32 plus length detects accidental corruption, not deliberate tampering.

crc32_init:
    mov word [cs:crc32_state_begin],0ffffh
    mov word [cs:crc32_state_begin+2],0ffffh
    clc
    ret

crc32_update:
    push ax
    push bx
    push cx
    push dx
    push si
    push ds
    push es
    or cx,cx
    jz .success
    mov ax,si
    add ax,cx
    jnc .valid
    or ax,ax
    jz .valid
    stc
    jmp .restore
.valid:
    ; One source override per byte; the two table reads use default DS.
    push ds
    pop es
    push cs
    pop ds
    mov ax,[crc32_state_begin]
    mov dx,[crc32_state_begin+2]
.byte:
    mov bl,[es:si]
    xor bl,al
    xor bh,bh
    shl bx,1
    mov al,ah
    mov ah,dl
    mov dl,dh
    xor dh,dh
    xor ax,[crc32_table_low+bx]
    xor dx,[crc32_table_high+bx]
    inc si
    loop .byte
    mov [crc32_state_begin],ax
    mov [crc32_state_begin+2],dx
.success:
    clc
.restore:
    pop es
    pop ds
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

crc32_final:
    cmp di,0fffch
    ja .bad
    push ax
    mov ax,[cs:crc32_state_begin]
    not ax
    mov [es:di],ax
    mov ax,[cs:crc32_state_begin+2]
    not ax
    mov [es:di+2],ax
    pop ax
    clc
    ret
.bad:
    stc
    ret
crc32_code_end:

; Split words save one index-shift instruction per input byte.
crc32_table_low:
%assign crc32_index 0
%rep 256
    %assign crc32_value crc32_index
    %rep 8
        %if crc32_value & 1
            %assign crc32_value (crc32_value >> 1) ^ 0xedb88320
        %else
            %assign crc32_value crc32_value >> 1
        %endif
    %endrep
    dw crc32_value & 0xffff
    %assign crc32_index crc32_index+1
%endrep
crc32_table_high:
%assign crc32_index 0
%rep 256
    %assign crc32_value crc32_index
    %rep 8
        %if crc32_value & 1
            %assign crc32_value (crc32_value >> 1) ^ 0xedb88320
        %else
            %assign crc32_value crc32_value >> 1
        %endif
    %endrep
    dw (crc32_value >> 16) & 0xffff
    %assign crc32_index crc32_index+1
%endrep
crc32_table_end:
crc32_state_begin:
    dd 0ffffffffh
crc32_state_end:
