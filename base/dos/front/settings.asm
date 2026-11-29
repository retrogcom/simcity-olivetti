; Extend the real SETTINGS.EXE video dialogue after its two unpackers run.
; Only the two exact supported stock files enable the in-memory extensions.
bits 16
cpu 8086
org 100h
start:
    cli
    mov ax,cs
    mov ss,ax
    mov sp,stack_top
    sti
    mov ds,ax
    mov es,ax
    mov bx,(stack_top-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jnc short $+5
    jmp near failed
    mov dx,filename
    mov ax,3d00h
    int 21h
    jnc short $+5
    jmp near failed
    mov [handle],ax
    call crc32_init
.read:
    mov bx,[handle]
    mov cx,512
    mov dx,buffer
    mov ah,3fh
    int 21h
    jnc short $+5
    jmp near failed
    or ax,ax
    jz .end
    mov cx,ax
    mov si,buffer
    call crc32_update
    jmp short .read
.end:
    mov bx,[handle]
    mov ah,3eh
    int 21h
    mov di,digest
    call crc32_final
    mov si,profile110
    mov cx,2
.match:
    mov ax,[digest]
    cmp ax,[si]
    jne .next
    mov ax,[digest+2]
    cmp ax,[si+2]
    je .found
.next:
    add si,profile_bytes
    loop .match
    jmp short .run
.found:
    mov [profile],si
    mov ax,3521h
    int 21h
    mov [previous],bx
    mov [previous+2],es
    mov dx,observe
    mov ax,2521h
    int 21h
    mov byte [installed],1
.run:
    mov dx,filename
    call run_child
    push ax
    call remove_hook
    pop ax
    mov ah,4ch
    int 21h
failed:
    mov dx,error_text
    mov ah,9
    int 21h
    mov ax,4c01h
    int 21h

; Restore through the old DOS handler when EXEC fails before startup.
remove_hook:
    cmp byte [installed],0
    je .done
    push ds
    lds dx,[previous]
    mov ax,2521h
    int 21h
    pop ds
    mov byte [installed],0
.done:
    ret

; The first version request in the unpacked C runtime has DS=child PSP.
; Do no DOS calls on this interrupt stack. Detach before running the CRT.
observe:
    pushf
    cmp ah,30h
    je short $+5
    jmp near .chain
    push bp
    mov bp,sp
    push ax
    push bx
    mov bx,[cs:profile]
    mov ax,ds
    add ax,10h
    add ax,[cs:bx+4]
    cmp ax,[ss:bp+6]
    je short $+5
    jmp near .leave
    mov ax,[cs:bx+6]
    cmp ax,[ss:bp+4]
    je short $+5
    jmp near .leave
    push cx
    push dx
    push si
    push di
    push ds
    push es
    mov ax,ds
    add ax,10h
    mov [cs:child_code],ax
    add ax,[cs:bx+8]
    mov ds,ax
    cld
    push cs
    pop es
    mov si,[cs:bx+10]
    mov di,choices
    mov cx,16
    mov word [si-18],14
    mov word [si-8],15
    rep movsw
    mov [cs:choices+34],cs
    mov [cs:choices+38],cs
    ; Count, initial index, and far pointer follow the original eight entries.
    mov word [si+6],10
    mov word [si+10],choices
    mov [si+12],cs
    mov si,[cs:bx+12]
    mov di,summary_original
    add si,12
    movsw
    movsw
    add si,4
    movsw
    movsw
    mov ax,[cs:child_code]
    mov es,ax
    ; Each far call replaces complete original instructions.
    mov di,[cs:bx+14]
    mov ax,initial_choice
    mov cx,7
    call patch_call
    mov di,[cs:bx+16]
    mov ax,accept_choice
    mov cx,9
    call patch_call
    mov di,[cs:bx+18]
    mov ax,read_mode
    mov cx,6
    call patch_call
    mov di,[cs:bx+20]
    mov ax,write_mode
    mov cx,5
    call patch_call
    ; Extended choices use the stock text configuration writer on save.
    mov di,[cs:bx+22]
    mov ax,text_format
    mov cx,6
    call patch_call
    mov di,[cs:bx+28]
    mov ax,copy_needed
    mov cx,5
    call patch_call
    xor ax,ax
    mov es,ax
    cli
    mov ax,[cs:previous]
    mov [es:84h],ax
    mov ax,[cs:previous+2]
    mov [es:86h],ax
    mov byte [cs:installed],0
    pop es
    pop ds
    pop di
    pop si
    pop dx
    pop cx
.leave:
    pop bx
    pop ax
    pop bp
.chain:
    popf
    jmp far [cs:previous]

patch_call:
    mov byte [es:di],9ah
    mov [es:di+1],ax
    mov [es:di+3],cs
    add di,5
    sub cx,5
    mov al,90h
    rep stosb
    ret

initial_choice:
    mov ax,[es:4]
    cmp byte [cs:extended],0
    je .base
    xor ax,ax
    mov al,[cs:extended]
.base:
    push bx
    mov bx,[cs:profile]
    mov bx,[cs:bx+10]
    mov [bx+40],ax
    pop bx
    retf

accept_choice:
    mov bx,[es:4]
    mov byte [cs:extended],0
    cmp bx,8
    jb .selected
    mov [cs:extended],bl
    mov bx,3
    cmp byte [cs:extended],8
    je .selected
    mov bx,5
.selected:
    mov [es:4],bx
    call summary_name
    push si
    mov si,[cs:profile]
    mov si,[cs:si+24]
    mov al,[bx+si]
    pop si
    retf

read_mode:
    push ax
    push bx
    push es
    mov bx,[cs:profile]
    mov bx,[cs:bx+26]
    mov es,[bx]
    mov al,[es:6]
    mov byte [cs:extended],0
    cmp al,'O'
    jne .colour
    mov byte [cs:extended],8
    mov al,'M'
    jmp short .save
.colour:
    cmp al,'D'
    jne .save
    mov byte [cs:extended],9
    mov al,'E'
.save:
    mov [es:6],al
    call summary_name
    pop es
    pop bx
    pop ax
    mov word [bp-10eh],0
    retf

write_mode:
    mov al,[es:6]
    cmp byte [cs:extended],0
    je .done
    mov al,'O'
    cmp byte [cs:extended],8
    je .done
    mov al,'D'
.done:
    cbw
    retf

; SCINST and SCMINST have already checked both installed graphics sets.
; Preserve the editor's disk-copy test for every stock video choice.
copy_needed:
    cmp byte [cs:extended],0
    jne .local
    cmp [es:4],ax
    retf
.local:
    cmp ax,ax
    retf

text_format:
    cmp byte [cs:extended],0
    jne .custom
    cmp word [es:8],0
    retf
.custom:
    cmp byte [cs:extended],0
    retf

summary_name:
    push bx
    push ax
    mov bx,[cs:profile]
    mov bx,[cs:bx+12]
    mov ax,[cs:summary_original]
    mov [bx+12],ax
    mov ax,[cs:summary_original+2]
    mov [bx+14],ax
    mov ax,[cs:summary_original+4]
    mov [bx+20],ax
    mov ax,[cs:summary_original+6]
    mov [bx+22],ax
    cmp byte [cs:extended],8
    jne .colour
    mov word [bx+12],mono_summary
    mov [bx+14],cs
.colour:
    cmp byte [cs:extended],9
    jne .done
    mov word [bx+20],colour_summary
    mov [bx+22],cs
.done:
    pop ax
    pop bx
    ret

%include "exec.inc"
%include "crc32.inc"
%include "settings_profiles.inc"
filename: db 'SETTINGS.EXE',0
error_text: db 'Cannot open SETTINGS.EXE or allocate memory.',13,10,'$'
mono_summary: db 'Olivetti 640x400 Monochrome',0
colour_summary: db 'Olivetti DEB/EGC 16 Color',0
mono_name: db ' Olivetti 640x400 Monochrome               ',0
colour_name: db ' Olivetti DEB/EGC 16 Color (640x400)       ',0
handle: dw 0
digest: dd 0
profile: dw 0
previous: dd 0
installed: db 0
extended: db 0
child_code: dw 0
summary_original: times 4 dw 0
choices: times 8 dd 0
    dw mono_name,0,colour_name,0
buffer: times 512 db 0
    times 512 db 0
stack_top:
