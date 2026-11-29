; DOS 3.3+, 8086. Identify the user's original executable, then run its profile.
bits 16
cpu 8086
org 100h
[map all]
start:
 cld
 mov ax,cs
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,stack_top
 mov [exec_tail+2],ax
 mov [exec_fcb1+2],ax
 mov [exec_fcb2+2],ax
 mov bx,(stack_top-$$+100h+15)/16
 mov ah,4ah
 int 21h
 jnc .open
 jmp failed
.open:
 mov dx,identifying
 mov ah,9
 int 21h
 mov dx,game_name
 mov ax,3d00h
 int 21h
 jnc .opened
 jmp failed
.opened:
 mov [handle],ax
 call crc32_init
.read:
 mov bx,[handle]
 mov dx,buffer
 mov cx,4096
 mov ah,3fh
 int 21h
 jnc short $+5
 jmp near .close_bad
 or ax,ax
 jz .eof
 add [length],ax
 adc word [length+2],0
 ; Bound work on unsupported files; no wraparound acceptance.
 cmp word [length+2],2
 jbe short $+5
 jmp near .close_bad
 mov si,buffer
 mov cx,ax
 call crc32_update
 jnc short $+5
 jmp near .close_bad
 jmp .read
.eof:
 mov bx,[handle]
 mov ah,3eh
 int 21h
 jnc short $+5
 jmp near failed
 mov di,digest
 call crc32_final
 mov si,profiles
 mov cx,2
.compare:
 mov ax,[length]
 cmp ax,[si]
 jne .next
 mov ax,[length+2]
 cmp ax,[si+2]
 jne .next
 mov ax,[digest]
 cmp ax,[si+4]
 jne .next
 mov ax,[digest+2]
 cmp ax,[si+6]
 je .found
.next:
 add si,17
 loop .compare
 jmp unsupported
.found:
 lea dx,[si+8]
 call is_pre286
 jz .exec
 mov dx,m24_110
 cmp byte [si+11],'0'
 je .exec
 mov dx,m24_112
.exec:
 mov bx,exec_block
 mov ax,4b00h
 int 21h
 ; Restore the parent's stack before using it (old DOS EXEC convention).
 mov bx,cs
 mov ss,bx
 mov sp,stack_top
 mov ds,bx
 mov es,bx
 jnc short $+5
 jmp near failed
 mov ah,4dh
 int 21h
 mov ah,4ch
 int 21h
.close_bad:
 mov bx,[handle]
 mov ah,3eh
 int 21h
failed:
 mov dx,error_message
 jmp message
unsupported:
 mov dx,unsupported_message
message:
 mov ah,9
 int 21h
 mov ax,4c01h
 int 21h
%include "cpu.inc"
m24_110: db "M24110.COM",0
m24_112: db "M24INST.COM",0
%include "crc32.inc"
%include "profiles.inc"
exec_block: dw 0
exec_tail: dw 80h,0
exec_fcb1: dw 5ch,0
exec_fcb2: dw 6ch,0
handle: dw 0
length: dd 0
digest: dd 0
identifying: db 'Identifying SIMCITY.EXE...',13,10,'$'
game_name: db 'SIMCITY.EXE',0
error_message: db 'Cannot read SIMCITY.EXE or run the matching installer profile.',13,10,'Keep all installer COM/DAT files together in the game directory.',13,10,'$',0
unsupported_message: db 'Unsupported SIMCITY.EXE. This package supports exact E1.10/E1.12 builds.',13,10,'No game files were changed.',13,10,'$',0
buffer: times 4096 db 0
stack_bottom: times 512 db 0
stack_top:
