/* L10 Q11 (OSTEP Ch. 5 homework (Code), Q1): set x = 100, fork, then both processes change x.
   POSIX only (fork): build and run on Linux/WSL:  gcc -std=c17 -Wall -Wextra q11_fork_x.c -o fork_x */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int x = 100;                       /* set before fork */
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }
    if (pid == 0) {                    /* child */
        printf("child  (pid %d): x = %d at %p\n", (int)getpid(), x, (void *)&x);
        x = 200;
        printf("child  (pid %d): x = %d after its own write\n", (int)getpid(), x);
        return 0;
    }
    x = 300;                           /* parent */
    waitpid(pid, NULL, 0);             /* child has finished: its write cannot have reached us */
    printf("parent (pid %d): x = %d at %p\n", (int)getpid(), x, (void *)&x);
    return 0;
}
