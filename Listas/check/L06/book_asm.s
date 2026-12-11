# L06 check: CS:APP 3e listings (AT&T, System V registers) run against the answer-key C by
# asm_vs_c.c. Assembled by MSYS2 gcc 15 (MinGW-w64, PE/COFF); the C side declares each
# function __attribute__((sysv_abi)), and the book's `long` is `long long` (Windows is LLP64).
        .text

# Practice Problem 3.35 (Figure in the problem statement, label renamed)
        .globl rfun_asm
rfun_asm:
        pushq   %rbx
        movq    %rdi, %rbx
        movl    $0, %eax
        testq   %rdi, %rdi
        je      .L2
        shrq    $2, %rdi
        call    rfun_asm
        addq    %rbx, %rax
.L2:
        popq    %rbx
        ret

# Practice Problem 3.37: answer-key instructions. Signature f(d0, d1, short *P, long i) puts
# xP in %rdx and i in %rcx, as the problem states.
        .globl e1_asm
e1_asm:                                  # P[1]
        movw    2(%rdx), %ax
        ret
        .globl e2_asm
e2_asm:                                  # P+3+i
        leaq    6(%rdx,%rcx,2), %rax
        ret
        .globl e3_asm
e3_asm:                                  # P[i*6-5]; the book's movw -10(%rdx,%rcx,12),%ax
        leaq    (%rcx,%rcx,2), %rax      # is rejected by as (scale must be 1, 2, 4 or 8)
        movw    -10(%rdx,%rax,4), %ax
        ret
        .globl e4_asm
e4_asm:                                  # P[2]
        movw    4(%rdx), %ax
        ret
        .globl e5_asm
e5_asm:                                  # &P[i+2]
        leaq    4(%rdx,%rcx,2), %rax
        ret
