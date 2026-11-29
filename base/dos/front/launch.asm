; SIMCITY.COM selects the EXE from the original Settings configuration.
bits 16
cpu 8086
org 100h
start:
    cld
    mov ax,cs
    cli
    mov ss,ax
    mov sp,stack_top
    sti
    mov ds,ax
    mov es,ax
    mov bx,(stack_top-$$+100h+15)/16+1027
    mov ah,4ah
    int 21h
    jnc short $+5
    jmp near failed
    mov dx,stock_cfg
    mov ax,3d00h
    int 21h
    jnc .read
    cmp ax,2
    jne short $+5
    jmp near original
    jmp failed
.read:
    mov bx,ax
    mov dx,data_buf
    mov cx,4097
    mov ah,3fh
    int 21h
    jnc short $+5
    jmp near failed
    mov [size_cfg],ax
    mov ah,3eh
    int 21h
    jnc short $+5
    jmp near failed
    mov cx,[size_cfg]
    cmp cx,13
    jae short $+5
    jmp near original
    mov si,data_buf
    mov di,key
    push cx
    mov cx,12
.find:
    lodsb
    or al,20h
    cmp al,[di]
    jne .ordinary
    inc di
    loop .find
    pop cx
    sub cx,12
.space:
    or cx,cx
    jnz short $+5
    jmp near original
    lodsb
    dec cx
    cmp al,' '
    je .space
    cmp al,9
    je .space
    cmp al,'O'
    je .mono
    cmp al,'D'
    je short $+5
    jmp near original

    mov dx,egc
    mov word [backup_ptr],egc_bak
    mov di,egc_cfg
    jmp short .selected
.ordinary:
    pop cx
    jmp near original
.mono:
    mov byte [cfg_screen_value+13],'M'
    mov word [cfg_graphics_value+14],04f4dh ; MO
    mov word [cfg_graphics_value+16],04f4eh ; NO
    mov dx,mono
    mov word [backup_ptr],mono_bak
    mov di,mono_cfg
.selected:
    mov [selected],dx
    mov [cfg],di
    cmp word [size_cfg],4096
    jbe short $+5
    jmp near failed
    mov ax,4300h
    int 21h
    jnc short $+5
    jmp near missing
    mov dx,loading_game
    mov ah,9
    int 21h
    mov cx,[size_cfg]
    mov si,data_buf
    mov di,compare_buf
    call cfg_normalize
    jnc short $+5
    jmp near failed
    mov [size_cfg],bx
    call sync_config
    jnc short $+5
    jmp near failed
    mov dx,loading_graphics
    mov ah,9
    int 21h
    jmp short launch
original:
    mov word [selected],stock
launch:
    mov bx,(stack_top-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jnc short $+5
    jmp near failed
    mov dx,[selected]
    call run_child
    jnc short $+5
    jmp near missing
    mov ah,4ch
    int 21h
missing:
    mov dx,msg_missing
    jmp short error
failed:
    mov dx,msg_error
error:
    mov ah,9
    int 21h
    mov ax,4c01h
    int 21h

; Restore a config left between renames by a previous interrupted run.
sync_config:
    mov dx,[backup_ptr]
    mov ax,4300h
    int 21h
    jnc short $+5
    jmp near .check
    mov dx,[cfg]
    mov ax,4300h
    int 21h
    jc .restore
    mov dx,[backup_ptr]
    mov ah,41h
    int 21h
    jnc short $+5
    jmp near .bad
    jmp short .check
.restore:
    mov dx,[backup_ptr]
    mov di,[cfg]
    mov ah,56h
    int 21h
    jnc short $+5
    jmp near .bad
.check:
    mov dx,[cfg]
    mov ax,3d00h
    int 21h
    jc .absent
    mov byte [had_cfg],1
    mov bx,ax
    mov dx,data_buf
    mov cx,[size_cfg]
    inc cx
    mov ah,3fh
    int 21h
    pushf
    mov di,ax
    mov ah,3eh
    int 21h
    popf
    jnc short $+5
    jmp near .bad
    cmp di,[size_cfg]
    jne .write
    mov cx,di
    mov di,compare_buf
    mov si,data_buf
    repe cmpsb
    je .good
    jmp short .write
.absent:
    cmp ax,2
    je short $+5
    jmp near .bad
.write:
    mov dx,temp
    xor cx,cx
    mov ah,3ch
    int 21h
    jnc short $+5
    jmp near .bad
    mov bx,ax
    mov cx,[size_cfg]
    mov dx,compare_buf
    mov ah,40h
    int 21h
    jc .close_fail
    cmp ax,[size_cfg]
    jne .close_fail
    mov ah,3eh
    int 21h
    jnc short $+5
    jmp near .bad
    cmp byte [had_cfg],0
    je .commit
    mov dx,[cfg]
    mov di,[backup_ptr]
    mov ah,56h
    int 21h
    jnc short $+5
    jmp near .bad
.commit:
    mov dx,temp
    mov di,[cfg]
    mov ah,56h
    int 21h
    jc .undo
    cmp byte [had_cfg],0
    je .good
    mov dx,[backup_ptr]
    mov ah,41h
    int 21h
    ret
.good:
    clc
    ret
.undo:
    cmp byte [had_cfg],0
    jne short $+5
    jmp near .bad
    mov dx,[backup_ptr]
    mov di,[cfg]
    mov ah,56h
    int 21h
    jmp short .bad
.close_fail:
    mov ah,3eh
    int 21h
.bad:
    stc
    ret

%include "exec.inc"
%include "config.inc"
key: db 'screen mode:'
loading_game: db 'Initializing SimCity, please wait',13,10,'$'
loading_graphics: db 'Please wait - loading graphics',13,10,'$'
stock_cfg: db 'SIMCITY.CFG',0
stock: db 'SIMCITY.EXE',0
egc: db 'SCEGC.EXE',0
mono: db 'SCMONO.EXE',0
egc_cfg: db 'SCEGC.CFG',0
mono_cfg: db 'SCMONO.CFG',0
temp: db 'SCMODE.$$$',0
egc_bak: db 'ODEGCCFG.SAV',0
mono_bak: db 'OMONOCFG.SAV',0
backup_ptr: dw 0
msg_missing: db 'Selected game executable missing. Install the renderer or run SETTINGS.',13,10,'$'
msg_error: db 'Cannot read or update the game configuration.',13,10,'$'
selected: dw 0
cfg: dw 0
size_cfg: dw 0
had_cfg: db 0
times 512 db 0
stack_top:
section .bss
data_buf: resb 8193
compare_buf: resb 8193

