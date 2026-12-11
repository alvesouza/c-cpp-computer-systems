/* L03 Q5 (CS:APP 3e PP 3.38): with M = 5, N = 7 gcc -O1 emits the book's address arithmetic.
   'long long' replaces 'long' because MinGW is LLP64 (long = 4 bytes); compile with
   gcc -O1 -S -mabi=sysv to get the System V argument registers (%rdi, %rsi) of the book. */
#define M 5
#define N 7
long long P[M][N];
long long Q[N][M];

long long sum_element(long long i, long long j) {
    return P[i][j] + Q[j][i];
}
