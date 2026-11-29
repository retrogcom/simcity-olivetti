; Shared transient EXEC. Preserve the command tail and FCBs inherited from DOS.
run_child:
    mov [args+2],cs
    mov [fcb1+2],cs
    mov [fcb2+2],cs
    push cs
    pop es
    mov bx,params
    mov [saved_sp],sp
    mov ax,4b00h
    int 21h
    mov bx,cs
    mov ss,bx
    mov sp,[cs:saved_sp]
    mov ds,bx
    mov es,bx
    jc .fail
    mov ah,4dh
    int 21h
    clc
    ret
.fail:
    mov al,1
    stc
    ret
params: dw 0
args: dw 80h,0
fcb1: dw 5ch,0
fcb2: dw 6ch,0
saved_sp: dw 0
