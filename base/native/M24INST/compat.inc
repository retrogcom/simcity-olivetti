; M24 substitutions for the E1.12 native colour backend.
; The 286 PUSHA frame includes the pre-instruction SP at byte 6.
; Keep flags and all live registers intact, including AX and BX.
%macro M24_SAVE_ALL 0
    push ax
    push cx
    push dx
    push bx
    mov bx,sp
    lea ax,[bx+8]
    push ax
    mov ax,[ss:bx+6]
    mov bx,[ss:bx]
    push bp
    push si
    push di
%endmacro

%macro M24_RESTORE_ALL 0
    pop di
    pop si
    pop bp
    pop bx                          ; discard saved SP
    pop bx
    pop dx
    pop cx
    pop ax
%endmacro

; Three-operand IMUL replacements. The callers overwrite flags immediately.
%macro M24_TIMES_3 0
    mov dx,ax                       ; DX is dead at both overview products
    shl ax,1
    add ax,dx
%endmacro
%macro M24_TIMES_12 0
    push dx                         ; DX can still be live in the clipped path
    M24_TIMES_3
    shl ax,1
    shl ax,1
    pop dx
%endmacro
%macro M24_TIMES_MINUS_5 0
    mov dx,cx                       ; restored by the LZSS copy epilogue
    shl cx,1
    shl cx,1
    add cx,dx
    neg cx
%endmacro
