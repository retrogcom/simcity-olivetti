; DOS PATH iterator, 8086. No file I/O, heap allocation or DOS interrupts.
; Near fontpath_first restarts from the environment at PSP CS:[2Ch].
; Near fontpath_next returns each subsequent semicolon-delimited PATH component.
; CF=0: CS:cpi_path holds a NUL-terminated candidate (128-byte caller buffer).
; CF=1: no further candidate; the previous buffer is left untouched.
; All GPRs, DS/ES and IF/DF are preserved. One non-reentrant CS context.
; Environment reads are capped at 32768 bytes and physical address A0000h.
; Missing PATH, missing terminators, zero/invalid/nonconventional environment
; pointers end safely. Empty components denote the current directory.
; Components too long for the candidate buffer are skipped, never truncated.

%macro FONTPATH_SAVE 0
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
%endmacro
%macro FONTPATH_RESTORE 0
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
%endmacro

fontpath_first:
    FONTPATH_SAVE
    mov byte [cs:fontpath_active],0
    call fontpath_find
    jc .done
    call fontpath_emit
.done:
    FONTPATH_RESTORE
    ret

fontpath_next:
    FONTPATH_SAVE
    call fontpath_emit
    FONTPATH_RESTORE
    ret

fontpath_find:
    mov ax,[cs:2ch]
    cmp ax,50h
    jae .not_low
    jmp .missing
.not_low:
    cmp ax,0a000h
    jb .conventional
    jmp .missing
.conventional:
    mov [cs:fontpath_segment],ax
    mov ds,ax
    mov dx,8000h
    cmp ax,9800h
    jbe .bounded
    mov dx,0a000h
    sub dx,ax
    shl dx,1
    shl dx,1
    shl dx,1
    shl dx,1
.bounded:
    xor si,si
.string:
    cmp si,dx
    jb .read
    jmp .missing
.read:
    cmp byte [si],0
    jne .nonempty
    jmp .missing
.nonempty:
    mov ax,dx
    sub ax,si
    cmp ax,5
    jb .skip
    mov al,[si]
    and al,0dfh
    cmp al,'P'
    jne .skip
    mov al,[si+1]
    and al,0dfh
    cmp al,'A'
    jne .skip
    mov al,[si+2]
    and al,0dfh
    cmp al,'T'
    jne .skip
    mov al,[si+3]
    and al,0dfh
    cmp al,'H'
    jne .skip
    cmp byte [si+4],'='
    jne .skip
    add si,5
    mov [cs:fontpath_cursor],si
.value:
    cmp si,dx
    jae .missing
    cmp byte [si],0
    je .found
    inc si
    jmp .value
.found:
    mov [cs:fontpath_end],si
    mov byte [cs:fontpath_active],1
    clc
    ret
.skip:
    cmp si,dx
    jae .missing
    cmp byte [si],0
    je .following
    inc si
    jmp .skip
.following:
    inc si
    jmp .string
.missing:
    stc
    ret

fontpath_emit:
.next_component:
    cmp byte [cs:fontpath_active],0
    jne .active
    stc
    ret
.active:
    mov ax,[cs:fontpath_segment]
    mov ds,ax
    mov bx,[cs:fontpath_cursor]
    mov si,bx
    mov dx,[cs:fontpath_end]
.scan:
    cmp si,dx
    je .last
    cmp byte [si],';'
    je .more
    inc si
    jmp .scan
.last:
    mov byte [cs:fontpath_active],0
    jmp .component
.more:
    mov ax,si
    inc ax
    mov [cs:fontpath_cursor],ax
.component:
    mov cx,si
    sub cx,bx
    xor bp,bp
    jcxz .measure
    mov al,[si-1]
    cmp al,5ch
    je .measure
    cmp al,'/'
    je .measure
    cmp al,':'
    je .measure
    inc bp
.measure:
    mov ax,cx
    add ax,bp
    add ax,7
    cmp ax,127
    jbe .fits
    jmp .next_component
.fits:
    mov si,bx
    xor di,di
    jcxz .separator
.copy:
    mov al,[si]
    mov [cs:cpi_path+di],al
    inc si
    inc di
    loop .copy
.separator:
    or bp,bp
    jz .suffix
    mov byte [cs:cpi_path+di],5ch
    inc di
.suffix:
    xor bx,bx
    mov cx,8
.filename:
    mov al,[cs:fontpath_filename+bx]
    mov [cs:cpi_path+di],al
    inc bx
    inc di
    loop .filename
    clc
    ret
fontpath_code_end:
fontpath_filename db 'EGA.CPI',0
fontpath_state_begin:
fontpath_segment dw 0
fontpath_cursor dw 0
fontpath_end dw 0
fontpath_active db 0
fontpath_state_end:
