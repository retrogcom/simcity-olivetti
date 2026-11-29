 ; 8086 equivalents with the same saved-register frame as the colour backend.
 ; The unused saved-SP slot contains BX; no caller reads that slot.
%macro pusha 0
 push ax
 push cx
 push dx
 push bx
 push bx
 push bp
 push si
 push di
%endmacro
%macro popa 0
 pop di
 pop si
 pop bp
 pop bx
 pop bx
 pop dx
 pop cx
 pop ax
%endmacro
%macro PUSHI 1
 push ax
 push bp
 mov bp,sp
 mov ax,%1
 xchg ax,[ss:bp+2]
 pop bp
%endmacro
%macro EGC_ENTER 1
 push bp
 mov bp,sp
 sub sp,%1
 pusha
 push ds
 push es
 cld
%endmacro
%macro EGC_EXIT 0
 pop es
 pop ds
 popa
 mov sp,bp
 pop bp
 cld
 retf
%endmacro
