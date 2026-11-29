 ; Generated once by scripts/make_picture_logic.py; bit-parallel 4x4 ordered dither.
 ; Source words are I,R,G,B at SS:SI + 0,80,160,240. Output ES:DI.
picture_dither_0:
    mov bp,40
.word:
    xor bx,bx
     ; threshold 0: B | G | I | R
    xor cx,cx
    mov ax,[ss:si+240]
    or cx,ax
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+80]
    or cx,ax
    and cx,0x8888
    or bx,cx
     ; threshold 8: (G & I) | (B & G & R) | (B & I & R)
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+80]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x4444
    or bx,cx
     ; threshold 2: G | I | R
    xor cx,cx
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+80]
    or cx,ax
    and cx,0x2222
    or bx,cx
     ; threshold 10: (G & I) | (B & G & R)
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x1111
    or bx,cx
    mov ax,bx
    stosw
    add si,2
    dec bp
    jnz .word
    ret
picture_dither_1:
    mov bp,40
.word:
    xor bx,bx
     ; threshold 12: (B & G & I) | (G & I & R)
    xor cx,cx
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x8888
    or bx,cx
     ; threshold 4: G | I
    xor cx,cx
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+0]
    or cx,ax
    and cx,0x4444
    or bx,cx
     ; threshold 14: G & I & R
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x2222
    or bx,cx
     ; threshold 6: (B & G) | (B & I) | (G & I) | (I & R)
    xor cx,cx
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x1111
    or bx,cx
    mov ax,bx
    stosw
    add si,2
    dec bp
    jnz .word
    ret
picture_dither_2:
    mov bp,40
.word:
    xor bx,bx
     ; threshold 3: G | I | (B & R)
    xor cx,cx
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x8888
    or bx,cx
     ; threshold 11: G & I
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    and cx,0x4444
    or bx,cx
     ; threshold 1: G | I | R
    xor cx,cx
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+80]
    or cx,ax
    and cx,0x2222
    or bx,cx
     ; threshold 9: (G & I) | (B & G & R) | (B & I & R)
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+80]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x1111
    or bx,cx
    mov ax,bx
    stosw
    add si,2
    dec bp
    jnz .word
    ret
picture_dither_3:
    mov bp,40
.word:
    xor bx,bx
     ; threshold 15: B & G & I & R
    xor cx,cx
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x8888
    or bx,cx
     ; threshold 7: (G & I) | (I & R) | (B & G & R)
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+160]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x4444
    or bx,cx
     ; threshold 13: G & I & R
    xor cx,cx
    mov ax,[ss:si+160]
    and ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x2222
    or bx,cx
     ; threshold 5: G | (B & I) | (I & R)
    xor cx,cx
    mov ax,[ss:si+160]
    or cx,ax
    mov ax,[ss:si+240]
    and ax,[ss:si+0]
    or cx,ax
    mov ax,[ss:si+0]
    and ax,[ss:si+80]
    or cx,ax
    and cx,0x1111
    or bx,cx
    mov ax,bx
    stosw
    add si,2
    dec bp
    jnz .word
    ret
