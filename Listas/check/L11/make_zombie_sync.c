/* TLPI Exercise 26-4: make_zombie.c without the sleep() race (List L11, Question 12).
   Linux only (fork, sigaction, sigsuspend); build: gcc -std=c17 -Wall -Wextra make_zombie_sync.c */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <libgen.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define CMD_SIZE 200

static volatile sig_atomic_t done = 0;

/* SIGCHLD handler: record the event only; reaping would destroy the zombie. */
static void on_sigchld(int sig) { (void)sig; done = 1; }

int main(int argc, char *argv[])
{
    char cmd[CMD_SIZE];
    pid_t childPid;
    sigset_t block, orig, waitmask;
    struct sigaction sa;
    (void)argc;

    setbuf(stdout, NULL);

    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &block, &orig) == -1) { perror("sigprocmask"); exit(EXIT_FAILURE); }
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = on_sigchld;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) { perror("sigaction"); exit(EXIT_FAILURE); }

    printf("Parent PID=%ld\n", (long) getpid());

    switch (childPid = fork()) {
    case -1:
        perror("fork"); exit(EXIT_FAILURE);
    case 0:
        printf("Child (PID=%ld) exiting\n", (long) getpid());
        _exit(EXIT_SUCCESS);
    default:
        waitmask = orig;
        sigdelset(&waitmask, SIGCHLD);
        while (!done)                       /* SIGCHLD stays blocked between tests */
            sigsuspend(&waitmask);          /* atomically unblock and sleep */
        /* SIGCHLD is blocked again here: system()'s own child cannot disturb us. */
        snprintf(cmd, CMD_SIZE, "ps | grep %s", basename(argv[0]));
        cmd[CMD_SIZE - 1] = '\0';
        system(cmd);

        if (kill(childPid, SIGKILL) == -1)
            perror("kill");
        sleep(3);
        printf("After sending SIGKILL to zombie (PID=%ld):\n", (long) childPid);
        system(cmd);
        exit(EXIT_SUCCESS);
    }
}
