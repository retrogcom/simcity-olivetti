; Resident controller for a single DOS MZ with a nonresident file overlay.
; All offsets in a profile descriptor refer to bytes after the MZ load image.
bits 16
cpu 8086
org 0
%macro must 0
    jnc %%ok
    jmp failure
%%ok:
%endmacro
start:
    cld
    mov bx,ds                       ; DOS supplies the real PSP here
    push cs
    pop ds
    mov [psp],bx
    mov es,bx
    mov ax,[es:2ch]
    mov [environment],ax
    mov si,81h
    xor cx,cx
    mov cl,[es:80h]
    push es
    pop ds
    push cs
    pop es
    mov di,args
    rep movsb
    mov byte [es:di],0
    push cs
    pop ds
    mov si,args
    call parse
    cmp byte [help],0
    je .version
    mov dx,msg_usage
    call print
    mov ax,4c00h
    int 21h
.version:
    mov ax,3000h
    int 21h
    cmp al,3
    ja .dos
    jb .old
    cmp ah,10                       ; DOS reports minor in decimal hundredths
    jae .dos
.old:
    mov dx,msg_dos
    jmp error
.dos:
    cmp byte [mouse_only],0
    je .install
    jmp check_main
.install:
    call find_self
    must
    mov dx,self_name
    mov ax,3d00h
    int 21h
    must
    mov [bundle],ax
    mov dx,msg_id
    call print
    mov dx,game_name
    mov ax,3d00h
    int 21h
    must
    mov bx,ax
    mov cx,1
    mov dx,0ee4eh                     ; two supported originals are 126542 bytes
    call hash_stream
    pushf
    mov ah,3eh
    int 21h
    popf
    must
    ; The worker independently checks original length and digest before patching.
    mov si,profiles_110
    cmp word [digest],0c45ah
    jne .v112
    cmp word [digest+2],0bffah
    je .identified
.v112:
    mov si,profiles_112
    cmp word [digest],0f598h
    jne .unsupported
    cmp word [digest+2],0f2bfh
    je .identified
.unsupported:
    mov dx,msg_game
    jmp error
.identified:
    mov [profile],si
    call configure_default
    jc config_error
    mov si,fronts
    call check_front
    must
    add si,FRONT_SIZE
    call check_front
    must
    mov bx,1000h
    mov ah,48h
    int 21h
    must
    mov [worker_seg],ax
    cmp byte [only],2
    je .mono
    mov si,[profile]
    call is_pre286
    jz .colour
    add si,PROFILE_SIZE
.colour:
    mov byte [is_colour],1
    call run_one
    must
    cmp byte [only],1
    je success
.mono:
    mov si,[profile]
    add si,2*PROFILE_SIZE
    mov byte [is_colour],0
    call run_one
    must
success:
    cmp byte [checking],0
    jne .done
    call configure_default
    jc config_error
    mov dx,msg_selected
    call print
.done:
    xor al,al
    jmp exit
config_error:
    mov dx,msg_config
    jmp error
failure:
    mov dx,msg_failure
error:
    call print
    cmp byte [committed],0
    jne .end
    ; Roll back only launchers we created in this invocation.
    mov si,fronts
    call undo_front
    add si,FRONT_SIZE
    call undo_front
.end:
    mov al,1
exit:
    mov ah,4ch
    int 21h

; Preflight the existing settings before installing. Commit only after every
; requested worker succeeds. Change one byte so sound, joystick, graphics
; set and the version-specific decoder text keep their original contents.
configure_default:
    mov dx,cfg_name
    mov ax,3d02h
    cmp byte [checking],0
    je .open
    mov al,0
.open:
    int 21h
    jnc .read
    ret
.read:
    mov bx,ax
    mov cx,4096
    mov dx,buffer
    mov ah,3fh
    int 21h
    jc .bad
    mov cx,ax
    cmp cx,13
    jb .bad
    mov si,buffer
    mov di,screen_key
.key:
    lodsb
    or al,20h
    cmp al,[di]
    jne .bad
    inc di
    dec cx
    cmp di,screen_key+12
    jne .key
.space:
    jcxz .bad
    lodsb
    dec cx
    cmp al,' '
    je .space
    cmp al,9
    je .space
    cmp al,21h
    jb .bad
    cmp byte [committed],0
    je .close
    mov dx,si
    sub dx,buffer+1
    xor cx,cx
    mov ax,4200h
    int 21h
    jc .bad
    mov byte [choice],'O'
    cmp byte [only],1
    jne .write
    mov dx,mono_exe
    mov ax,4300h
    int 21h
    jnc .write
    cmp ax,2
    jne .bad
    mov byte [choice],'D'
.write:
    mov dx,choice
    mov cx,1
    mov ah,40h
    int 21h
    jc .bad
    cmp ax,1
    jne .bad
.close:
    mov ah,3eh
    int 21h
.return:
    ret
.bad:
    mov ah,3eh
    int 21h
    stc
    ret

; Copy executable path from the environment trailer written by DOS EXEC.
find_self:
    mov ax,[environment]
    or ax,ax
    jz .bad
    mov es,ax
    xor di,di
    mov cx,7ff0h
.loop:
    cmp word [es:di],0
    je .tail
    inc di
    loop .loop
.bad:
    push cs
    pop es
    stc
    ret
.tail:
    cmp word [es:di+2],1
    jb .bad
    add di,4
    mov si,di
    push es
    pop ds
    push cs
    pop es
    mov di,self_name
    mov cx,127
.copy:
    lodsb
    stosb
    or al,al
    jz .copied
    loop .copy
    push cs
    pop ds
    jmp .bad
.copied:
    push cs
    pop ds
    mov si,self_name
    mov di,cpi_name
    mov bx,di
.dir:
    lodsb
    stosb
    cmp al,5ch
    je .slash
    cmp al,':'
    jne .next
.slash:
    mov bx,di
.next:
    or al,al
    jnz .dir
    mov di,bx
    mov si,cpi_leaf
    mov cx,8
    rep movsb
    clc
    ret

; Parse once. The child receives the established /C, /F and CPI path syntax.
parse:
.next:
    lodsb
    cmp al,32
    je .next
    cmp al,9
    je .next
    or al,al
    jz .done
    lea bx,[si-1]
.endtoken:
    lodsb
    cmp al,32
    je .token
    cmp al,9
    je .token
    or al,al
    jnz .endtoken
    ; args has two trailing zero bytes. SI advances to the second at EOF.
.token:
    mov byte [si-1],0
    jmp .classify
.done:
    cmp byte [raw],0
    je .parsed
    cmp word [fontpath],0
    jne usage
.parsed:
    ret
.classify:
    cmp byte [bx],'/'
    je .switch
    cmp word [fontpath],0
    jne usage
    mov [fontpath],bx
    jmp .next
.switch:
    inc bx
    mov di,options
.opt:
    mov dx,[di]
    or dx,dx
    jz usage
    push si
    push di
    mov si,bx
    mov di,dx
.cmp:
    lodsb
    cmp al,'a'
    jb .upper
    cmp al,'z'
    ja .upper
    sub al,32
.upper:
    scasb
    jne .miss
    or al,al
    jnz .cmp
    pop di
    pop si
    mov al,[di+4]
    mov di,[di+2]
    cmp di,only
    jne .save
    cmp byte [di],0
    je .save
    cmp [di],al
    jne usage
.save:
    mov [di],al
    jmp .next
.miss:
    pop di
    pop si
    add di,5
    jmp .opt
usage:
    mov dx,msg_usage
    call print
    mov ax,4c01h
    int 21h

; SI = profile descriptor. Check both embedded slices. Read only this CPU/version.
run_one:
    mov [current],si
    mov bx,[bundle]
    call seek_slice
    jnc short $+5
    jmp near .bad
    xor cx,cx
    mov dx,[si+4]
    call hash_stream
    jnc short $+5
    jmp near .bad
    lea di,[si+6]
    call same_digest
    je short $+5
    jmp near .bad
    add si,10
    call seek_slice
    jnc short $+5
    jmp near .bad
    xor cx,cx
    mov dx,[si+4]
    call hash_stream
    jnc short $+5
    jmp near .bad
    lea di,[si+6]
    call same_digest
    je short $+5
    jmp near .bad
    cmp byte [checking],0
    jne .load
    mov si,fronts
    call put_front
    jnc short $+5
    jmp near .bad
    add si,FRONT_SIZE
    call put_front
    jnc short $+5
    jmp near .bad
.load:
    mov si,[current]
    mov bx,[bundle]
    call seek_slice
    jnc short $+5
    jmp near .bad
    mov es,[worker_seg]
    xor di,di
    xor ax,ax
    mov cx,8000h
    rep stosw
    mov cx,[si+4]
    mov dx,100h
    push ds
    push es
    pop ds
    mov ah,3fh
    int 21h
    pop ds
    jnc short $+5
    jmp near .bad
    cmp ax,cx
    je short $+5
    jmp near .bad
    call run_worker
    push cs
    pop es
    or al,al
    jnz .bad
    cmp byte [checking],0
    jne .ok
    mov byte [committed],1
.ok:
    clc
    ret
.bad:
    push cs
    pop es
    stc
    ret

; Worker-private prefix. No DOS child process, extra disk file or resident TSR.
; 40h/42h = fallback CPI far pointer, 44h = shared file handle, 46h = recipe
; offset dword, 4ah = far return address. The real PSP continues to own DOS handles.
run_worker:
    mov ax,[environment]
    mov [es:2ch],ax
    mov word [es:40h],cpi_name
    mov [es:42h],cs
    mov ax,[bundle]
    mov [es:44h],ax
    mov ax,[si+10]
    mov [es:46h],ax
    mov ax,[si+12]
    mov [es:48h],ax
    mov word [es:4ah],.returned
    mov [es:4ch],cs
    mov di,81h
    cmp byte [checking],0
    je .font
    mov si,opt_check
    mov cx,3
    rep movsb
.font:
    cmp byte [is_colour],0
    je .tail
    cmp byte [raw],0
    je .path
    mov si,opt_raw
    mov cx,3
    rep movsb
.path:
    mov si,[fontpath]
    or si,si
    jz .tail
    mov al,32
    stosb
.copy:
    lodsb
    or al,al
    jz .tail
    stosb
    jmp .copy
.tail:
    mov ax,di
    sub ax,81h
    cmp ax,126
    ja .args_bad
    mov [es:80h],al
    mov al,13
    stosb
    mov [saved_sp],sp
    mov ax,es
    mov ds,ax
    mov ss,ax
    mov sp,0fffeh
    push ax
    mov bx,100h
    push bx
    retf
.returned:
    mov bx,cs
    mov ss,bx
    mov sp,[cs:saved_sp]
    mov ds,bx
    mov es,bx
    cld
    ret
.args_bad:
    mov al,1
    ret

seek_slice:
    mov dx,[si]
    mov cx,[si+2]
    mov ax,4200h
    int 21h
    ret
same_digest:
    mov ax,[digest]
    cmp ax,[di]
    jne .out
    mov ax,[digest+2]
    cmp ax,[di+2]
.out:
    ret
; CRC the requested number of bytes at the handle's current position.
hash_stream:
    mov [remaining],dx
    mov [remaining+2],cx
    call crc32_init
.loop:
    mov cx,4096
    cmp word [remaining+2],0
    jne .read
    cmp [remaining],cx
    jae .read
    mov cx,[remaining]
    jcxz .done
.read:
    mov dx,buffer
    mov ah,3fh
    int 21h
    jc .bad
    cmp ax,cx
    jne .bad
    sub [remaining],ax
    sbb word [remaining+2],0
    push si
    mov si,buffer
    call crc32_update
    pop si
    jc .bad
    jmp .loop
.done:
    mov di,digest
    call crc32_final
    ret
.bad:
    stc
    ret

; Frontend record: name, bytes, length, expected CRC, present and owned flags.
check_front:
    push si
    mov cx,[si+4]
    mov di,[si+2]
    mov [check_bytes],di
    call crc32_init
    mov si,di
    call crc32_update
    mov di,digest
    call crc32_final
    pop si
    lea di,[si+6]
    call same_digest
    jne .bad
    mov dx,[si]
    mov ax,3d00h
    int 21h
    jnc .open
    cmp ax,2
    jne .bad
    clc
    ret
.open:
    mov bx,ax
    mov dx,buffer
    mov cx,[si+4]
    inc cx
    mov ah,3fh
    int 21h
    pushf
    push ax
    mov ah,3eh
    int 21h
    pop ax
    popf
    jc .bad
    cmp ax,[si+4]
    jne .bad
    mov cx,ax
    push si
    mov si,[check_bytes]
    mov di,buffer
    repe cmpsb
    pop si
    jne .bad
    mov byte [si+10],1
    clc
    ret
.bad:
    mov dx,msg_conflict
    call print
    stc
    ret
put_front:
    cmp byte [si+10],0
    jne .ok
    mov dx,[si]
    xor cx,cx
    mov ah,5bh                       ; create new, never truncate
    int 21h
    jc .bad
    mov bx,ax
    mov byte [si+11],1
    mov dx,[si+2]
    mov cx,[si+4]
    mov ah,40h
    int 21h
    pushf
    push ax
    mov ah,3eh
    int 21h
    jc .close_bad
    pop ax
    popf
    jc .bad
    cmp ax,[si+4]
    jne .bad
    call check_front                 ; reread both size and bytes
    ret
.close_bad:
    pop ax
    popf
.bad:
    stc
    ret
.ok:
    clc
    ret
undo_front:
    cmp byte [si+11],0
    je .done
    mov dx,[si]
    mov ah,41h
    int 21h
.done:
    ret
print:
    mov ah,9
    int 21h
    ret
%include "cpu.inc"
%include "crc32.inc"
%include "mouse.inc"
%include "directory.inc"
FRONT_SIZE equ 12
PROFILE_SIZE equ 20
options:
    dw str_c,checking
    db 1
    dw str_f,raw
    db 1
    dw str_colour,only
    db 1
    dw str_color,only
    db 1
    dw str_mono,only
    db 2
    dw str_mouse,mouse_only
    db 1
    dw str_help,help
    db 1
    dw 0
str_c db 'C',0
str_f db 'F',0
str_colour db 'COLOUR',0
str_color db 'COLOR',0
str_mono db 'MONO',0
str_mouse db 'MOUSE',0
str_help db '?',0
opt_check db ' /C'
opt_raw db ' /F'
cpi_leaf db 'EGA.CPI',0
cfg_name db 'SIMCITY.CFG',0
mono_exe db 'SCMONO.EXE',0
screen_key db 'screen mode:'
choice db 'O'
msg_config db 'Cannot select video in SIMCITY.CFG. Check the file or select video in SETTINGS.',13,10,'$'
msg_selected db 'Default video saved. Type SIMCITY to play or SETTINGS to change video.',13,10,'$'
game_name db 'SIMCITY.EXE',0
msg_dos db 'Colour/mono setup supports DOS 3.1 and later.',13,10,'$'
msg_id db 'Identifying SIMCITY.EXE...',13,10,'$'
msg_game db 'Unsupported SIMCITY.EXE. English DOS 1.10 or 1.12 required.',13,10,'$'
msg_conflict db 'Launcher damaged or a different SIMCITY.COM/SETTINGS.COM already exists.',13,10,'$'
msg_failure db 'Setup stopped. Check the files, free memory and disk space.',13,10,'$'
msg_usage db 'Run from your installed SimCity game directory:',13,10
          db '  [path\]INSTALL [/C] [/MONO or /COLOUR] [path-to-EGA.CPI or /F]',13,10
          db '  [path\]INSTALL /MOUSE',13,10
          db '/C checks inputs without writing. Default installs both renderers.',13,10,'$'
checking db 0
raw db 0
only db 0
mouse_only db 0
help db 0
committed db 0
is_colour db 0
fontpath dw 0
psp dw 0
environment dw 0
bundle dw 0
current dw 0
profile dw 0
worker_seg dw 0
saved_sp dw 0
check_bytes dw 0
digest dd 0
remaining dd 0
args times 130 db 0
self_name times 130 db 0
cpi_name times 140 db 0
buffer times 4096 db 0
times 512 db 0
stack_top:
image_end:

