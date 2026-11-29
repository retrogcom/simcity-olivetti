; Optional native one-bit artwork for the E1.10 monochrome renderer.
bits 16
cpu 8086
org LOAD_OFFSET
%include "../M110/macros.inc"

dw native_picture_intro, native_picture_scenario, native_picture_choice
dw start_picture, native_picture_guard, draw_picture
%include "../M112/picture_select.inc"

start_picture:
    mov word [cs:output_y],0
    mov word [cs:phase],0
    jmp native_picture_width

draw_picture:
    cmp byte [cs:picture_mono],0
    jne .mono
    jmp OLD_ROW
.mono:
    pusha
    push ds
    push es
    cld
    call CURSOR_FLUSH
    push ss
    pop ds
    mov ax,0b800h
    mov es,ax
    ; Copy the decoded row once or twice to expand 336 or 348 lines to 398.
    mov ax,398
    sub ax,[cs:picture_height]
    sub [cs:phase],ax
    jnc .single
    mov ax,[cs:picture_height]
    add [cs:phase],ax
    call .copy
.single:
    call .copy
    pop es
    pop ds
    popa
    inc si
    retf
.copy:
    mov bx,[cs:output_y]
    inc word [cs:output_y]
    mov ax,bx
    and ax,3
    mov cl,13
    shl ax,cl
    mov di,ax
    shr bx,1
    shr bx,1
    mov ax,80
    mul bx
    add di,ax
    lea si,[bp-196h]
    mov cx,40
    rep movsw
    ret

align 2
output_y: dw 0
phase: dw 0
picture_choice: dw 0
picture_height: dw 350
picture_stride: dw 320
picture_mono: db 0
mono_intro_name: db 'MONO\MONONTRO.PPF',0
mono_scenario_name: db 'MONO\MONOSCEN.PPF',0
align 2
mono_title_rects: dw 202,96,236,310,202,320,236,532,249,211,283,424
colour_title_rects: dw 209,96,242,310,209,320,242,532,254,211,286,424

