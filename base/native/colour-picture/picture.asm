; Colour title and scenario picture upload in the stock 80-byte loop slot.
; The decoder has just returned the number of bytes produced for this row.
bits 16
cpu 8086
org 0
read_row equ $$-17
scale_row:
    cmp ax, 320
    jne short finished
    ; BP-2 is the loader's zero-initialized, now unused initial Y coordinate.
    ; Duplicate 48 evenly spaced source rows, using the same buffer twice.
    sub word [bp-2], 48
    jnc .single
    add word [bp-2], 350
    call draw_row
.single:
    call draw_row
    cmp si, 398
    jb short read_row
    jmp short finished

draw_row:
    mov ax, 1
    push ax                 ; height
    add ax, [bp-4]
    push ax                 ; width
    lea ax, [bp-196h]
    push ss
    push ax                 ; decoded planar scanline
    push si                 ; destination Y
    inc si
    xor ax, ax
    push ax                 ; destination X
    call far [0cd1ah]       ; existing Olivetti planar image uploader
    add sp, 12
    ret
times 80-($-$$) db 90h
finished:                   ; existing short-picture fill and file cleanup

