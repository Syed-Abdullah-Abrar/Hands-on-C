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
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>

#define ASSERT_TEST(cond, msg) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL: %s:%d: %s\n", __func__, __LINE__, msg); \
            return 0; \
        } \
    } while (0)

int main(void) {
    printf("====================================================\n");
    printf(" Adversarial Probe: minish SIGINT Errno Preservation\n");
    printf("====================================================\n");

    shell_init_signals();

    /* Test 1: Raise SIGINT with non-zero errno when STDOUT is valid */
    printf("Probing SIGINT with errno=123 (normal stdout) ... ");
    errno = 123;
    raise(SIGINT);
    ASSERT_TEST(errno == 123, "sigint_handler failed to restore errno 123");
    printf("PASS (errno preserved: 123)\n");

    /* Test 2: Raise SIGINT when STDOUT is closed */
    /* This forces write(STDOUT_FILENO, ...) in sigint_handler to fail with EBADF */
    /* If errno is not restored, errno will be corrupted to EBADF (9) */
    printf("Probing SIGINT with closed stdout (forcing write failure) ... ");
    int saved_stdout = dup(STDOUT_FILENO);
    ASSERT_TEST(saved_stdout >= 0, "dup(STDOUT_FILENO) failed");
    close(STDOUT_FILENO);

    errno = 42;
    raise(SIGINT);
    int observed_errno = errno;

    /* Restore stdout immediately for reporting */
    dup2(saved_stdout, STDOUT_FILENO);
    close(saved_stdout);

    if (observed_errno != 42) {
        fprintf(stderr, "FAIL: errno was overwritten by write error! Expected 42, got %d (%s)\n",
                observed_errno, strerror(observed_errno));
        return 1;
    }
    printf("PASS (write failed with EBADF internally, but errno restored to 42)\n");

    /* Test 3: Multiple signals with various standard errno values */
    printf("Probing SIGINT with various errno values ... ");
    int test_errnos[] = { EINTR, ECHILD, ENOENT, EACCES, ENOMEM, ERANGE, 0 };
    for (size_t i = 0; i < sizeof(test_errnos)/sizeof(test_errnos[0]); i++) {
        errno = test_errnos[i];
        raise(SIGINT);
        ASSERT_TEST(errno == test_errnos[i], "errno mismatch after raise(SIGINT)");
    }
    printf("PASS (all 7 standard errno values preserved)\n");

    printf("====================================================\n");
    printf("ALL SIGINT ERRNO RESTORATION PROBES PASSED [OK]\n");
    printf("====================================================\n");
    return 0;
}
