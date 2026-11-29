; English E1.12 / Olivetti-Logitech R1.20
bits 16
cpu 8086

%ifdef CHECKER
org 100h
check_main:
    mov ax,3509h
    int 21h
    call identify
    mov dx,match
    jc .report
    mov ax,3533h
    int 21h
    mov dx,no_match
    mov ax,es
    or ax,bx
    jz .report
    lea di,[bx+10h]         ; driver identification documented in MOUSE.DOC
    mov si,driver_id
    mov cx,driver_id_end-driver_id
    cld
    repe cmpsb
    jne .report
    mov dx,other_hook
.report:
    mov ah,9
    int 21h
    mov ax,4c00h
    int 21h
match:    db "Olivetti R1.20 keyboard mouse matched. SimCity filter will activate.",13,10,"$"
no_match: db "Keyboard mouse not matched. SimCity uses stock input.",13,10,"$"
other_hook: db "R1.20 present, but IRQ1 handler differs. SimCity uses stock input.",13,10,"$"
driver_id: db "LOGITECH MOUSE DRIVER R1.20"
driver_id_end:
%else
%ifdef E110
%define OLD_IRQ 000ah
%define SCAN_OPERAND 046fh
%define KEY_HANDLER 0449h
%else
%define OLD_IRQ 000ch
%define SCAN_OPERAND 0471h
%define KEY_HANDLER 044bh
%endif
org LOAD_OFFSET
    dw install, classify

; Called with DS pointing at the game's input code. Keep the DOS vector
; installation and removal conventions, including the old vector at DS:000C.
install:
    mov ax,3509h
    int 21h
    mov [OLD_IRQ],bx
    mov [OLD_IRQ+2],es
    push cx
    push si
    call identify
    mov ax,0026h             ; original near CALL displacement at 0682:0471
    jnc .select
    mov [cs:driver_segment],es
    mov ax,069ceh-06c93h    ; near CALL to the classifier trampoline
.select:
    mov [SCAN_OPERAND],ax
    pop si
    pop cx
    mov dx,KEY_HANDLER
    mov ax,2509h
    int 21h
    retf

; The game already holds the port 60h byte in AL. A set carry tells the
; stock IRQ1 wrapper to chain to the driver and preserve BIOS typeahead.
classify:
    push es
    mov es,[cs:driver_segment]
    cmp byte [es:1597h],0    ; driver is consuming keyboard command responses
    jne .mouse
    cmp byte [es:10c8h],0    ; the driver's own remaining movement-byte count
    jne .mouse
    cmp al,0feh
    je .mouse
    cmp al,077h
    jb .key
    cmp al,07dh
    jbe .mouse
    cmp al,0f7h
    jb .key
    cmp al,0f9h
    jbe .mouse
.key:
    pop es
    clc
    retf
.mouse:
    pop es
    stc
    retf
driver_segment: dw 0
%endif

; Verify the live IRQ1 vector and the whole handler, including the state
; offsets and packet decoder. ES:BX stays intact. CRC-16/CCITT, seed FFFF.
identify:
    cmp bx,10e4h
    jne .different
    mov si,bx
    mov cx,134dh-10e4h
    mov ax,0ffffh
.byte:
    xor ah,[es:si]
    inc si
    mov dl,8
.bit:
    shl ax,1
    jnc .next
    xor ax,1021h
.next:
    dec dl
    jnz .bit
    loop .byte
    cmp ax,0d900h
    jne .different
    stc
    ret
.different:
    clc
    ret
