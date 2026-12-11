# L05 check: the CS:APP 3e listings, typed in verbatim (AT&T, System V argument registers),
# so the driver asm_vs_c.c can run them against the C derived in the answer key.
# Assembled by MSYS2 gcc 15 (MinGW-w64, PE/COFF). The C side declares every function
# __attribute__((sysv_abi)); `long` in the book (LP64) is `long long` on Windows (LLP64).
# Link with -Wl,--image-base=0x400000 -Wl,--disable-dynamicbase so the absolute jump-table
# operand of switch_prob (a 32-bit sign-extended address, as in the book) fits.
        .text

# Practice Problem 3.5
        .globl decode1_asm
decode1_asm:
        movq    (%rdi), %r8
        movq    (%rsi), %rcx
        movq    (%rdx), %rax
        movq    %r8, (%rsi)
        movq    %rcx, (%rdx)
        movq    %rax, (%rdi)
        ret

# Practice Problem 3.14: each sequence wrapped as int f(a); %eax is zeroed first so the
# set instruction's byte is the whole return value (xorl goes before the test: it clobbers flags).
        .globl t14a_asm
t14a_asm:
        xorl    %eax, %eax
        testq   %rdi, %rdi
        setge   %al
        ret
        .globl t14b_asm
t14b_asm:
        xorl    %eax, %eax
        testw   %di, %di
        sete    %al
        ret
        .globl t14c_asm
t14c_asm:
        xorl    %eax, %eax
        testb   %dil, %dil
        seta    %al
        ret
        .globl t14d_asm
t14d_asm:
        xorl    %eax, %eax
        testl   %edi, %edi
        setle   %al
        ret

# Homework Problem 3.58
        .globl decode2_asm
decode2_asm:
        subq    %rdx, %rsi
        imulq   %rsi, %rdi
        movq    %rsi, %rax
        salq    $63, %rax
        sarq    $63, %rax
        xorq    %rdi, %rax
        ret

# Homework Problem 3.60
        .globl loop_asm
loop_asm:
        movl    %esi, %ecx
        movl    $1, %edx
        movl    $0, %eax
        jmp     .L2
.L3:
        movq    %rdi, %r8
        andq    %rdx, %r8
        orq     %r8, %rax
        salq    %cl, %rdx
.L2:
        testq   %rdx, %rdx
        jne     .L3
        rep; ret

# Homework Problem 3.63 (Figure 3.53 re-assembled; addresses replaced by labels)
        .globl switch_prob_asm
switch_prob_asm:
        sub     $0x3c, %rsi
        cmp     $0x5, %rsi
        ja      .Lc3
        jmpq    *.Ltab(,%rsi,8)
.La1:
        lea     0x0(,%rdi,8), %rax
        retq
.Laa:
        mov     %rdi, %rax
        sar     $0x3, %rax
        retq
.Lb2:
        mov     %rdi, %rax
        shl     $0x4, %rax
        sub     %rdi, %rax
        mov     %rax, %rdi
.Lbf:
        imul    %rdi, %rdi
.Lc3:
        lea     0x4b(%rdi), %rax
        retq

        .section .rdata,"dr"
        .p2align 3
# x/6gx 0x4006f8: a1 c3 a1 aa b2 bf
.Ltab:
        .quad   .La1, .Lc3, .La1, .Laa, .Lb2, .Lbf
