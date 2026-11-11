#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "shell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <assert.h>

#define NUM_BURST_CHILDREN 25

int main(void) {
    printf("====================================================\n");
    printf(" Adversarial Probe: minish Zombie Process Reaping   \n");
    printf("====================================================\n");

    /* Test 1: Single zombie child reaping */
    printf("Probing single zombie harvesting ... ");
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        _exit(42);
    }

    /* Wait briefly for child to terminate into zombie */
    usleep(20000); /* 20 ms */

    /* Verify child is indeed a zombie: waitpid with WNOWAIT returns child pid without reaping */
    siginfo_t info;
    memset(&info, 0, sizeof(info));
    int wait_res = waitid(P_PID, (id_t)pid, &info, WEXITED | WNOWAIT | WNOHANG);
    if (wait_res != 0 || info.si_pid != pid) {
        fprintf(stderr, "Pre-condition failed: child was not in zombie state\n");
        return 1;
    }

    /* Call shell_reap_zombies() to harvest the zombie */
    shell_reap_zombies();

    /* Verify child has been completely reaped: waitpid should now fail with ECHILD */
    int status;
    pid_t check_pid = waitpid(pid, &status, WNOHANG);
    if (check_pid != -1 || errno != ECHILD) {
        fprintf(stderr, "FAIL: child %d was not reaped by shell_reap_zombies (res=%d, errno=%d)\n",
                (int)pid, (int)check_pid, errno);
        return 1;
    }
    printf("PASS (zombie detected, harvested, waitpid confirmed ECHILD)\n");

    /* Test 2: Burst zombie children reaping */
    printf("Probing burst zombie harvesting (%d children) ... ", NUM_BURST_CHILDREN);
    pid_t burst_pids[NUM_BURST_CHILDREN];
    for (int i = 0; i < NUM_BURST_CHILDREN; i++) {
        burst_pids[i] = fork();
        if (burst_pids[i] < 0) {
            perror("fork");
            return 1;
        }
        if (burst_pids[i] == 0) {
            _exit(i);
        }
    }

    /* Wait for all burst children to terminate */
    usleep(50000); /* 50 ms */

    /* Harvest all zombies */
    shell_reap_zombies();

    /* Verify all burst children are reaped */
    int all_reaped = 1;
    for (int i = 0; i < NUM_BURST_CHILDREN; i++) {
        errno = 0;
        pid_t r = waitpid(burst_pids[i], &status, WNOHANG);
        if (r != -1 || errno != ECHILD) {
            fprintf(stderr, "FAIL: burst child %d not reaped (r=%d, errno=%d)\n",
                    (int)burst_pids[i], (int)r, errno);
            all_reaped = 0;
        }
    }
    if (!all_reaped) {
        return 1;
    }
    printf("PASS (all %d burst zombies harvested cleanly)\n", NUM_BURST_CHILDREN);

    /* Test 3: Idempotent reap when no zombies exist */
    printf("Probing idempotent reap with no zombies ... ");
    shell_reap_zombies();
    printf("PASS (returned immediately without hanging)\n");

    printf("====================================================\n");
    printf("ALL ZOMBIE HARVESTING PROBES PASSED [OK]\n");
    printf("====================================================\n");
    return 0;
}
