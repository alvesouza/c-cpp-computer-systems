/* H&P 6e Exercise 4.14: (a) do the read set B[2i+4] and write set B[4i+5] ever meet?
   (b) the renamed loop computes the same final A, B, C as the original;
   (c) the restructured loop computes the same A, B as the original.
   Build: gcc -std=c17 -O2 -Wall -Wextra hp4_14_deps.c -o hp4_14_deps */
#include <stdio.h>
#include <string.h>

int main(void) {
    /* (a) */
    int meet = 0;
    for (int i = 0; i < 100; i++)
        for (int j = 0; j < 100; j++)
            if (2 * i + 4 == 4 * j + 5) meet++;
    printf("(a) pairs (i, j) with 2i+4 == 4j+5: %d\n", meet);

    /* (b) original vs renamed (T for S1's A, A1 for S3's A, C1 for S4's C; S2's B renamed to B1) */
    double A[100], B[100], C[100], D[100], c = 1.5;
    double A0[100], B0[100], C0[100];
    for (int i = 0; i < 100; i++) { A[i] = i + 1; B[i] = 2 * i - 3; C[i] = 0.5 * i; D[i] = 7 - i; }
    memcpy(A0, A, sizeof A); memcpy(B0, B, sizeof B); memcpy(C0, C, sizeof C);
    for (int i = 0; i < 100; i++) {
        A[i] = A[i] * B[i];  /* S1 */
        B[i] = A[i] + c;     /* S2 */
        A[i] = C[i] * c;     /* S3 */
        C[i] = D[i] * A[i];  /* S4 */
    }
    double T[100], B1[100], A1[100], C1[100];
    for (int i = 0; i < 100; i++) {
        T[i]  = A0[i] * B0[i];
        B1[i] = T[i] + c;
        A1[i] = C0[i] * c;
        C1[i] = D[i] * A1[i];
    }
    int okb = memcmp(A, A1, sizeof A) == 0 && memcmp(B, B1, sizeof B) == 0 && memcmp(C, C1, sizeof C) == 0;
    printf("(b) renamed loop gives same A, B, C: %s\n", okb ? "yes" : "NO");

    /* (c) original vs restructured (S2 of iteration i feeds S1 of iteration i+1) */
    double P[101], Q[101], R[101], S[101], P2[101], Q2[101];
    for (int i = 0; i < 101; i++) { P[i] = i; Q[i] = 3 - i; R[i] = 0.25 * i; S[i] = 2; }
    memcpy(P2, P, sizeof P); memcpy(Q2, Q, sizeof Q);
    for (int i = 0; i < 100; i++) {
        P[i] = P[i] + Q[i];        /* S1: A[i] = A[i] + B[i] */
        Q[i + 1] = R[i] + S[i];    /* S2: B[i+1] = C[i] + D[i] */
    }
    P2[0] = P2[0] + Q2[0];
    for (int i = 0; i < 99; i++) {            /* every iteration independent */
        Q2[i + 1] = R[i] + S[i];
        P2[i + 1] = P2[i + 1] + Q2[i + 1];
    }
    Q2[100] = R[99] + S[99];
    int okc = memcmp(P, P2, sizeof P) == 0 && memcmp(Q, Q2, sizeof Q) == 0;
    printf("(c) restructured loop gives same A, B: %s\n", okc ? "yes" : "NO");
    return !(meet == 0 && okb && okc);
}
