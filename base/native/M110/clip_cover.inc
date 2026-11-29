 ; AX/DX/BX/CX: left/top/right/bottom. CF=1 for null clip or one
 ; bounded valid rectangle covering the whole area. BP and DS preserved.
mono_clip_covers:
    push bp
    mov es,[cs:clip_seg]
    cmp word [es:0C3Ah],0
    je .yes
    les si,[es:0C38h]
    mov di,64
.scan:
    cmp si,0FFF8h
    ja .no
    cmp word [es:si],0FFFFh
    je .no
    mov bp,[es:si]
    cmp bp,[es:si+4]
    jg .no
    mov bp,[es:si+2]
    cmp bp,[es:si+6]
    jg .no
    cmp dx,[es:si]
    jl .next
    cmp ax,[es:si+2]
    jl .next
    cmp cx,[es:si+4]
    jg .next
    cmp bx,[es:si+6]
    jle .yes
.next:
    add si,8
    jc .no
    dec di
    jnz .scan
.no:
    pop bp
    clc
    ret
.yes:
    pop bp
    stc
    ret
