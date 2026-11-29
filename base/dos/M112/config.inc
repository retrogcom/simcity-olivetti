; Native DOS configuration normalizer. Authored source; no game data.
; Near entry cfg_normalize:
;   DS:SI / CX = input (at most 4096 bytes, no segment wrap).
;   ES:DI = distinct output buffer, 8192 bytes, no segment wrap.
;   CF clear, BX = output length on success; CF set, BX = 0 on failure.
;   Preserves DS, ES, SI, DI, CX, BP, IF and DF. AX and DX are scratch.
;   Other incoming flags are restored except the returned CF.
; On failure an output prefix may have been written; never publish it.
; Keys match only at input start or after LF, case-insensitively. Replace
; their complete values up to CR/LF; preserve all other bytes exactly.
; Reject NUL outside replaced values, missing/duplicate keys and invalid bounds.
; Some original SETTINGS builds NUL-terminate Graphics Set before CR/LF.
; The caller must keep input/output/code/stack spans disjoint.

cfg_normalize:
    push bp
    mov bp,sp
    pushf
    push cx
    push si
    push di
    push ds
    push es
    sub sp,6
    mov [ss:bp-14],di             ; initial output offset
    mov word [ss:bp-16],8192      ; remaining capacity
    mov word [ss:bp-18],0         ; seen-key bit set
    cld
    cmp cx,4096
    jbe .input_count_ok
    jmp .failed
.input_count_ok:
    mov ax,si
    add ax,cx
    jnc .input_span_ok
    or ax,ax                     ; exact endpoint 10000h is legal
    jz .input_span_ok
    jmp .failed
.input_span_ok:
    cmp di,0E000h
    jbe .output_span_ok
    jmp .failed
.output_span_ok:
.line_start:
    or cx,cx
    jnz .try_screen
    jmp .finished
.try_screen:
    mov bx,cfg_screen_key
    mov dx,12
    call cfg_match_key
    jc .try_graphics
    test word [ss:bp-18],1
    jz .screen_new
    jmp .failed
.screen_new:
    or word [ss:bp-18],1
    add si,12
    sub cx,12
    mov bx,cfg_screen_value
    mov dx,14
    jmp .replace
.try_graphics:
    mov bx,cfg_graphics_key
    mov dx,13
    call cfg_match_key
    jc .copy
    test word [ss:bp-18],2
    jz .graphics_new
    jmp .failed
.graphics_new:
    or word [ss:bp-18],2
    add si,13
    sub cx,13
    mov bx,cfg_graphics_value
    mov dx,21
.replace:
    mov al,[cs:bx]
    call cfg_put_byte
    jc .failed
    inc bx
    dec dx
    jnz .replace
.skip_value:
    or cx,cx
    jz .finished
    mov al,[si]
    cmp al,13
    je .copy
    cmp al,10
    je .copy
    inc si
    dec cx
    jmp .skip_value
.copy:
    or cx,cx
    jz .finished
    lodsb
    dec cx
    or al,al
    jz .failed
    call cfg_put_byte
    jc .failed
    cmp al,10
    jne .copy
    jmp .line_start
.finished:
    cmp word [ss:bp-18],3
    jne .failed
    mov bx,di
    sub bx,[ss:bp-14]
    lea sp,[bp-12]
    pop es
    pop ds
    pop di
    pop si
    pop cx
    popf
    pop bp
    clc
    ret
.failed:
    xor bx,bx
    lea sp,[bp-12]
    pop es
    pop ds
    pop di
    pop si
    pop cx
    popf
    pop bp
    stc
    ret

; DS:SI/CX input, CS:BX lowercase key, DX length. CF clear iff equal.
; Preserve all arguments and DI; AX is scratch. No look beyond input.
cfg_match_key:
    push bx
    push si
    push dx
    cmp cx,dx
    jb .different
.next:
    mov al,[si]
    cmp al,'A'
    jb .folded
    cmp al,'Z'
    ja .folded
    or al,20h
.folded:
    cmp al,[cs:bx]
    jne .different
    inc si
    inc bx
    dec dx
    jnz .next
    pop dx
    pop si
    pop bx
    clc
    ret
.different:
    pop dx
    pop si
    pop bx
    stc
    ret

; Append AL, preserving AL and all live arguments. Uses caller's BP frame.
cfg_put_byte:
    cmp word [ss:bp-16],0
    je .full
    stosb
    dec word [ss:bp-16]
    clc
    ret
.full:
    stc
    ret
cfg_code_end:
cfg_screen_key: db 'screen mode:'
cfg_graphics_key: db 'graphics set:'
cfg_screen_value: db 'Screen Mode: M'
cfg_graphics_value: db 'Graphics Set: MONODAT'
cfg_data_end:
