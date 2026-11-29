; SCMouse release relay, 8086 real mode. This image is appended to the
; resident renderer segment. The first six words are build metadata.
bits 16
cpu 8086
org LOAD_OFFSET

dw callback_entry, callback_finish, read_buttons, original_begin + 2
dw original_read + 2, game_data_segment

mouse_busy equ 02a7h
mouse_buttons equ 0f14h
left_bit equ 1
right_bit equ 2
left_release equ 04h
right_release equ 10h

callback_entry:
    pushf
    cli
    push ds
    mov ds,[cs:original_begin+2]
    cmp byte [mouse_busy],0
    jne .busy
    inc byte [mouse_busy]
    pop ds
    popf
    jmp far [cs:original_begin]

.busy:
    ; A nested callback can run while a UI handler waits for button-up.
    ; Record release coordinates, and let button reads see the release.
    ; A newer down sample invalidates an older pending edge for that button.
    test bl,left_bit
    jnz .left_down
    test al,left_release
    jz .right
    and byte [cs:buttons_allowed],~left_bit
    mov [cs:left_x],cx
    mov [cs:left_y],dx
    mov byte [cs:newest_bit],left_bit
    jmp short .right
.left_down:
    or byte [cs:buttons_allowed],left_bit
.right:
    test bl,right_bit
    jnz .right_down
    test al,right_release
    jz .return
    and byte [cs:buttons_allowed],~right_bit
    mov [cs:right_x],cx
    mov [cs:right_y],dx
    mov byte [cs:newest_bit],right_bit
    jmp short .return
.right_down:
    or byte [cs:buttons_allowed],right_bit
.return:
    pop ds
    popf
    retf

read_buttons:
    ; Replace only the mouse portion of the stock button getter.
    ; Its keyboard-button checks still run.
    mov al,[mouse_buttons]
    and al,[cs:buttons_allowed]
    and ax,left_bit | right_bit
    jmp far [cs:original_read]

callback_finish:
    pushf
    cli
    push ds
    cmp byte [cs:buttons_allowed],0ffh
    je .done

    ; Publish all observed releases before consuming a pending edge, so
    ; callers reading buttons between here and the replay see the new state.
    mov ds,[cs:game_data_segment]
    mov bl,[mouse_buttons]
    and bl,[cs:buttons_allowed]
    mov [mouse_buttons],bl
    xor bh,bh

    ; If both are pending, deliver the older release first. Each retains
    ; its own coordinates so release hit-testing uses the original position.
    test byte [cs:buttons_allowed],left_bit
    jnz .right
    test byte [cs:buttons_allowed],right_bit
    jnz .left
    cmp byte [cs:newest_bit],left_bit
    je .right
.left:
    or byte [cs:buttons_allowed],left_bit
    mov ax,left_release
    mov cx,[cs:left_x]
    mov dx,[cs:left_y]
    jmp short .replay
.right:
    or byte [cs:buttons_allowed],right_bit
    mov ax,right_release
    mov cx,[cs:right_x]
    mov dx,[cs:right_y]
.replay:
    ; Keep the guard owned throughout replay. Re-enter after acquisition
    ; with the original far return frame to keep stack depth constant.
    pop ds
    popf
    jmp far [cs:original_begin]
.done:
    mov ds,[cs:original_begin+2]
    dec byte [mouse_busy]
    pop ds
    popf
    retf

original_begin: dw 02bah,0682h  ; raw 6ADA, after the original guard
original_read: dw 036dh,0576h   ; raw 5ACD, keyboard checks
game_data_segment: dw 033aah
buttons_allowed: db 0ffh
newest_bit: db 0
left_x: dw 0
left_y: dw 0
right_x: dw 0
right_y: dw 0
