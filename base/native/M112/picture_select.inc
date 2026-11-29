; Optional original monochrome pictures. Test independently for each screen.
; DOS attribute query uses no handle or buffer; a missing file selects CEGA.
native_picture_intro:
    push ax
    push dx
    mov ax,336
    mov dx,mono_intro_name
    call picture_choose
    push ds
    push es
    push si
    push di
    push cx
    push ds
    pop es
    push cs
    pop ds
    mov si,colour_title_rects
    cmp byte [cs:picture_mono],0
    je .rects
    mov si,mono_title_rects
.rects:
    mov di,2B32h
    mov cx,12
    cld
    rep movsw
    pop cx
    pop di
    pop si
    pop es
    pop ds
    pop dx
    pop ax
    mov bx,[cs:picture_choice]
    retf
native_picture_scenario:
    push ax
    push dx
    mov ax,348
    mov dx,mono_scenario_name
    call picture_choose
    pop dx
    pop ax
    mov bx,[cs:picture_choice]
    retf
picture_choose:
    push cx
    push di
    push ds
    mov di,ax
    mov byte [cs:picture_mono],0
    mov word [cs:picture_choice],0
    mov word [cs:picture_height],350
    mov word [cs:picture_stride],320
    push cs
    pop ds
    mov ax,4300h
    int 21h
    jc .done
    test cx,10h
    jnz .done
    mov byte [cs:picture_mono],1
    mov word [cs:picture_choice],20
    mov [cs:picture_height],di
    mov word [cs:picture_stride],80
.done:
    pop ds
    pop di
    pop cx
    ret
native_picture_choice:
    mov bx,[cs:picture_choice]
    retf
native_picture_width:
    mov ax,[cs:picture_stride]
    mov [ss:bp-6],ax
    retf
native_picture_guard:
    cmp ax,[cs:picture_stride]
    jne .no
    cmp si,[cs:picture_height]
    jae .no
    stc
    retf
.no:
    clc
    retf
