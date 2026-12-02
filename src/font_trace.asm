EXTERN g_originalPrintLeftUnicode:QWORD
EXTERN ObservePrintLeftUnicode:PROC

.code
PrintLeftUnicodeTraceThunk PROC
    sub rsp, 0A8h

    mov [rsp+40h], rcx
    mov [rsp+48h], rdx
    mov [rsp+50h], r8
    mov [rsp+58h], r9
    movdqu xmmword ptr [rsp+60h], xmm2
    movdqu xmmword ptr [rsp+70h], xmm3

    mov rax, [rsp+0D0h]
    mov [rsp+20h], rax
    mov rax, [rsp+0D8h]
    mov [rsp+28h], rax
    mov rcx, [rsp+40h]
    mov rdx, [rsp+48h]
    movdqu xmm2, xmmword ptr [rsp+60h]
    movdqu xmm3, xmmword ptr [rsp+70h]
    call ObservePrintLeftUnicode

    mov rcx, [rsp+40h]
    mov rdx, [rsp+48h]
    mov r8, [rsp+50h]
    mov r9, [rsp+58h]
    movdqu xmm2, xmmword ptr [rsp+60h]
    movdqu xmm3, xmmword ptr [rsp+70h]
    add rsp, 0A8h
    jmp qword ptr [g_originalPrintLeftUnicode]
PrintLeftUnicodeTraceThunk ENDP
END
