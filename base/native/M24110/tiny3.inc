 ; Early colour3x3 COPY path for the city overview. CPU286, no tables/locals.
 ; images.inc dispatches egc_image_upload here before its EGC_ENTER54 setup;
 ; egc_image_upload_generic must label the original generic FAR entry setup.
 ; FAR cdecl(x,y,sourceOffset,sourceSegment,width,height), caller pops args.
 ; Reject unless3x3,COPY,trims0,x0..637,y0..EGC_LOGICAL_HEIGHT-3,sourceOffset<=FFF4.
 ; Rejection restores the exact entry stack/register/DF/IF state before fallback.
 ; Success preserves all registers, clears DF, preserves IF; exactly12 source
 ; bytes and12/24 video bytes read/written for phases0..5/6..7. No ports.
 ; External: egc_rows,egc_reverse_planes,egc_image_upload_generic,EGC_EXIT.

egc_tiny3_entry:
    push bp
    mov bp,sp
    cmp word [ss:bp+14],3
    jne egc_tiny3_shape_fallback
    cmp word [ss:bp+16],3
    jne egc_tiny3_shape_fallback
    M24_SAVE_ALL
    mov ax,[012Ah]
    or ax,[012Ch]
    or al,[011Bh]
    jnz egc_tiny3_fallback
    cmp word [ss:bp+6],637
    ja egc_tiny3_fallback
    cmp word [ss:bp+8],EGC_LOGICAL_HEIGHT-3
    ja egc_tiny3_fallback
    cmp word [ss:bp+10],0FFF4h
    ja egc_tiny3_fallback

egc_tiny3_accepted:
    push ds
    push es
    cld
    mov ax,[ss:bp+6]
    mov cx,ax
    and cx,7
    shr ax,1
    shr ax,1
    shr ax,1
    mov si,[ss:bp+10]
    mov ds,[ss:bp+12]
    mov bx,[ss:bp+8]
    shl bx,1
    mov di,[cs:egc_rows+bx]
    add di,ax
    mov dx,[cs:egc_rows+bx+2]
    add dx,ax
    mov bx,[cs:egc_rows+bx+4]
    add bx,ax
    mov bp,dx                     ; row0=DI,row1=BP,row2=BX
    cmp cl,5
    ja egc_tiny3_words
    mov ch,0E0h
    shr ch,cl
%assign T3P 0
%rep 4
    mov es,[cs:egc_reverse_planes+T3P*2]
%assign T3R 0
%rep 3
%if T3R=0
%define T3DEST di
%elif T3R=1
%define T3DEST bp
%else
%define T3DEST bx
%endif
    mov al,[si+T3R*4+T3P]
    shr al,cl
    mov ah,[es:T3DEST]
    xor al,ah
    and al,ch
    xor al,ah
    mov [es:T3DEST],al
%assign T3R T3R+1
%endrep
%assign T3P T3P+1
%endrep
    EGC_EXIT                      ; POPA restores the original BP frame first

 ; Each word path has a constant coverage mask. ROR places the source's top
 ; three bits into the little-endian two-byte destination with one shift.
%macro EGC_TINY3_WORDS 2
%assign T3P 0
%rep 4
    mov es,[cs:egc_reverse_planes+T3P*2]
%assign T3R 0
%rep 3
%if T3R=0
%define T3DEST di
%elif T3R=1
%define T3DEST bp
%else
%define T3DEST bx
%endif
    mov al,[si+T3R*4+T3P]
     ; The following mask selects only original AL bits5..7; stale AH is
     ; outside that mask and needs no clearing, even for arbitrary source bytes.
    xchg al,ah
%rep 8-%1
    rol ax,1
%endrep
    mov dx,[es:T3DEST]
    xor ax,dx
    and ax,%2
    xor ax,dx
    mov [es:T3DEST],ax
%assign T3R T3R+1
%endrep
%assign T3P T3P+1
%endrep
    EGC_EXIT
%endmacro

egc_tiny3_words:
    cmp cl,6
    jne egc_tiny3_phase7
    EGC_TINY3_WORDS 6,08003h
egc_tiny3_phase7:
    EGC_TINY3_WORDS 7,0C001h
egc_tiny3_fallback:
    M24_RESTORE_ALL
egc_tiny3_shape_fallback:
    pop bp
    jmp egc_image_upload_generic
egc_tiny3_end:
%undef T3DEST
