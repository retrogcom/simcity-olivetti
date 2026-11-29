bits 16
cpu 8086
org 0
[map all]
%include "branches.inc"
%include "macros.inc"
code_start:
native_init:
    push bp
    mov bp,sp
    push ds
    push es
    push si
    push di
    mov [cs:game_ds],ds
    mov ax,cs
    sub ax,0431Eh
    mov [cs:herc_init+2],ax
    mov [cs:graphics_seg],ax
    mov [cs:original_exit+2],ax
    mov si,original_wrappers
    mov cx,15
.init_pointers:
    mov [cs:si+2],ax
    add si,4
    loop .init_pointers
    mov ax,cs
    sub ax,039D5h
    mov [cs:original_tile+2],ax
    mov ax,cs
    sub ax,1EFDh
    mov [cs:clip_seg],ax
    mov ax,cs
    sub ax,02FB3h
    mov [cs:layout_ptr+2],ax
    mov ax,0040h
    int 10h
    mov ah,0Fh
    int 10h
    cmp al,40h
    je .mode_ok
    mov ax,3
    int 10h
    xor ax,ax
    jmp .done
.mode_ok:
    call far [cs:herc_init]
    or ax,ax
    jz .done
    push ax
    mov ax,48
    push ax
    xor ax,ax
    push ax
    call far [cs:layout_ptr]
    add sp,4
    pop ax
.done:
    pop di
    pop si
    pop es
    pop ds
    pop bp
    cld
    retf
native_exit:
    mov ax,3
    int 10h
    retf

native_invert:
    push bp
    mov bp,sp
    call cursor_touch_rect
    pop bp
    jmp far [cs:original_invert]
native_readback:
    push bp
    mov bp,sp
    call cursor_touch_rect
    pop bp
    jmp far [cs:original_readback]

native_image_inner:
    call cursor_touch_image
    jmp far [cs:original_image_inner]

native_mask_inner:
    call cursor_touch_image
    jmp far [cs:original_mask_inner]
native_line:
    push bp
    mov bp,sp
    call cursor_touch_rect
    pop bp
    jmp far [cs:original_line]
native_line_inner:
    push bp
    mov bp,sp
    call cursor_touch_rect
    pop bp
    jmp far [cs:original_line_inner]
native_fill_or:
    push bp
    mov bp,sp
    call cursor_touch_rect
    pop bp
    jmp far [cs:original_fill_or]
%include "ui.inc"
%include "tile.inc"
%include "maptile.inc"
%include "clip_cover.inc"
%include "overview.inc"
%include "cursor_defer.inc"
%include "sprite.inc"
%include "animation.inc"
%include "lzss.inc"
%include "picture.inc"
code_end:
align 2
picture_procs: dw picture_dither_0,picture_dither_1,picture_dither_2,picture_dither_3
map_batch_ready: db 0
align 2
game_ds: dw 0
graphics_seg: dw 0
clip_seg: dw 0
original_wrappers:
original_fill: dw 01A6Bh,0
original_invert: dw 01BD0h,0
original_readback: dw 01C24h,0
original_image: dw 01E87h,0
original_image_inner: dw 01E9Ah,0
original_mask: dw 01C80h,0
original_mask_inner: dw 01C93h,0
original_line: dw 021F7h,0
original_line_inner: dw 0220Ah,0
original_fill_or: dw 01A49h,0
    times 5 dd 0
original_tile: dw 059h,0
herc_init: dw 01910h,0
original_exit: dw 027A2h,0
layout_ptr: dw 01572h,0
animation_state_begin:
animation_phase: db 0
animation_rejected: db 0
align 2
animation_count: dw 0
animation_dirty_count: dw 0
animation_dirty_spans: times 56 db 0
animation_coverage: times 128 db 0
animation_union_x1: dw 0FFFFh
animation_union_y1: dw 0FFFFh
animation_union_x2: dw 0
animation_union_y2: dw 0
animation_map_ptr: dw 01A8h,0
animation_sprite_ptr: dw 0Ch,0
animation_descriptors: times 140 db 0
animation_tile_buffer: times 32 db 0
animation_state_end:
%include "cursor_defer_data.inc"
backend_image_end:
