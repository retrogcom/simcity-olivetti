; English E1.12 / Olivetti-Logitech R1.20
bits 16
cpu 8086

%ifdef CHECKER
org 100h
check_main:
    mov ax,3509h
    int 21h
    call identify
    jnc .unmatched
    mov dx,match
    cmp bx,0cdeh
    jne .report
    mov dx,att_match
    jmp short .report
.unmatched:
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
att_match: db "AT&T Mouse 6300 R1.00 keyboard mouse matched. SimCity filter will activate.",13,10,"$"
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
.command_test:
    cmp byte [es:1597h],0    ; driver is consuming keyboard command responses
    jne .mouse
.phase_test:
    cmp byte [es:10c8h],0    ; the driver's own remaining movement-byte count
    jne .mouse
    cmp al,0feh
    je .mouse
    cmp al,077h
    jb .key
.make_limit:
    cmp al,07dh
    jbe .mouse
    cmp al,0f7h
    jb .key
.break_limit:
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

%ifndef CHECKER
; Earlier releases may have artwork immediately after the original keyboard
; module. Leave that range in place and put only the detector at the end.
    jmp near probe
identify equ $-3
    times PROBE_OFFSET-LOAD_OFFSET-($-$$) db 0
%else
identify:
%endif
probe:
    cmp bx,10e4h
    je .r120
    cmp bx,0cdeh
    jne .different
    mov cx,0efch-0cdeh
    mov si,5005h
    jmp short .crc
.r120:
    mov cx,134dh-10e4h
    mov si,0d900h
.crc:
    push si
    mov si,bx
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
    pop si
    cmp ax,si
    jne .different
%ifndef CHECKER
    ; Set the tested operands once when installing the game's IRQ handler.
    ; Both paths are needed when SimCity reinstalls its handler after a mode change.
    mov ax,1597h
    mov dx,10c8h
    mov cx,0f97dh
    cmp bx,10e4h
    je .select
    mov ax,10bbh
    mov dx,0cc2h
    mov cx,0ff7fh
.select:
    mov [cs:classify.command_test+3],ax
    mov [cs:classify.phase_test+3],dx
    mov [cs:classify.make_limit+1],cl
    mov [cs:classify.break_limit+1],ch
%endif
    stc
    ret
.different:
    clc
    ret
