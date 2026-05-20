; ============================================================
; Auto-generated x86 asm (MASM, Win32)
; ============================================================
.386
.model flat, c
option casemap:none

.data

.code
toFloat PROC
    push ebp
    mov ebp, esp
    sub esp, 4
    mov eax, DWORD PTR [ebp+8]
    push eax
    fild DWORD PTR [esp]
    add esp, 4
    fstp DWORD PTR [ebp-4]
    fld DWORD PTR [ebp-4]
    jmp toFloat_ret_0
toFloat_ret_0:
    mov esp, ebp
    pop ebp
    ret
toFloat ENDP

sum PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    mov eax, DWORD PTR [ebp+8]
    push eax
    mov eax, DWORD PTR [ebp+12]
    pop ecx
    add eax, ecx
    mov DWORD PTR [ebp-4], eax
    mov eax, DWORD PTR [ebp-4]
    mov DWORD PTR [ebp-8], eax
    mov eax, DWORD PTR [ebp-8]
    push eax
    mov eax, 1
    pop ecx
    add eax, ecx
    mov DWORD PTR [ebp-4], eax
    mov eax, DWORD PTR [ebp-4]
    jmp sum_ret_1
sum_ret_1:
    mov esp, ebp
    pop ebp
    ret
sum ENDP

rec PROC
    push ebp
    mov ebp, esp
    mov eax, DWORD PTR [ebp+8]
    push eax
    mov eax, 1
    pop ecx
    add eax, ecx
    jmp rec_ret_2
rec_ret_2:
    mov esp, ebp
    pop ebp
    ret
rec ENDP

main PROC
    push ebp
    mov ebp, esp
    sub esp, 20
    mov eax, 3
    mov DWORD PTR [ebp-4], eax
    mov eax, DWORD PTR [ebp-4]
    push eax
    call toFloat
    add esp, 4
    fstp DWORD PTR [ebp-8]
    mov eax, 65
    mov DWORD PTR [ebp-12], eax
    mov eax, DWORD PTR [ebp-12]
    push eax
    mov eax, DWORD PTR [ebp-4]
    push eax
    call sum
    add esp, 8
    mov DWORD PTR [ebp-16], eax
    mov eax, 10
    mov DWORD PTR [ebp-20], eax
    mov eax, 1
    push eax
    mov eax, DWORD PTR [ebp-20]
    push eax
    call sum
    add esp, 8
    mov DWORD PTR [ebp-16], eax
    mov eax, DWORD PTR [ebp-16]
    push eax
    call rec
    add esp, 4
    jmp main_ret_3
main_ret_3:
    mov esp, ebp
    pop ebp
    ret
main ENDP

END main
