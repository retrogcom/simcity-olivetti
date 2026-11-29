%define EGC_LOGICAL_HEIGHT 398
 ; Every conditional branch is 286-safe: inverse SHORT over a NEAR JMP.
 ; Use unqualified Jcc operands; LOOP/JCXZ remain hardware short branches.
%imacro jo 1
    db 71h,3
    jmp near %1
%endmacro
%imacro jno 1
    db 70h,3
    jmp near %1
%endmacro
%imacro jb 1
    db 73h,3
    jmp near %1
%endmacro
%imacro jc 1
    db 73h,3
    jmp near %1
%endmacro
%imacro jnae 1
    db 73h,3
    jmp near %1
%endmacro
%imacro jae 1
    db 72h,3
    jmp near %1
%endmacro
%imacro jnb 1
    db 72h,3
    jmp near %1
%endmacro
%imacro jnc 1
    db 72h,3
    jmp near %1
%endmacro
%imacro je 1
    db 75h,3
    jmp near %1
%endmacro
%imacro jz 1
    db 75h,3
    jmp near %1
%endmacro
%imacro jne 1
    db 74h,3
    jmp near %1
%endmacro
%imacro jnz 1
    db 74h,3
    jmp near %1
%endmacro
%imacro jbe 1
    db 77h,3
    jmp near %1
%endmacro
%imacro jna 1
    db 77h,3
    jmp near %1
%endmacro
%imacro ja 1
    db 76h,3
    jmp near %1
%endmacro
%imacro jnbe 1
    db 76h,3
    jmp near %1
%endmacro
%imacro js 1
    db 79h,3
    jmp near %1
%endmacro
%imacro jns 1
    db 78h,3
    jmp near %1
%endmacro
%imacro jp 1
    db 7Bh,3
    jmp near %1
%endmacro
%imacro jpe 1
    db 7Bh,3
    jmp near %1
%endmacro
%imacro jnp 1
    db 7Ah,3
    jmp near %1
%endmacro
%imacro jpo 1
    db 7Ah,3
    jmp near %1
%endmacro
%imacro jl 1
    db 7Dh,3
    jmp near %1
%endmacro
%imacro jnge 1
    db 7Dh,3
    jmp near %1
%endmacro
%imacro jge 1
    db 7Ch,3
    jmp near %1
%endmacro
%imacro jnl 1
    db 7Ch,3
    jmp near %1
%endmacro
%imacro jle 1
    db 7Fh,3
    jmp near %1
%endmacro
%imacro jng 1
    db 7Fh,3
    jmp near %1
%endmacro
%imacro jg 1
    db 7Eh,3
    jmp near %1
%endmacro
%imacro jnle 1
    db 7Eh,3
    jmp near %1
%endmacro
