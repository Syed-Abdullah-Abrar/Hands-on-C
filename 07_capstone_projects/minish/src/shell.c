#include "shell.h"
#include "builtin.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

static void sigint_handler(int sig) {
    (void)sig;
    int saved_errno = errno;
    const char msg[] = "\nminish$ ";
    ssize_t nw = write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    (void)nw;
    errno = saved_errno;
}

void shell_init_signals(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);
}

void shell_reap_zombies(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        /* Harvest background zombie cleanly */
    }
}

int shell_execute_pipeline(pipeline_t* pl) {
    if (pl == NULL || pl->num_commands == 0) {
        return 0;
    }

    /* Single standalone builtin command */
    if (pl->num_commands == 1 && is_builtin(pl->commands[0].argv[0])) {
        command_t* cmd = &pl->commands[0];
        int saved_stdin = -1;
        int saved_stdout = -1;
        int redirect_failed = 0;

        if (cmd->input_file != NULL) {
            saved_stdin = dup(STDIN_FILENO);
            int in_fd = open(cmd->input_file, O_RDONLY);
            if (in_fd < 0) {
                fprintf(stderr, "minish: %s: %s\n", cmd->input_file, strerror(errno));
                redirect_failed = 1;
            } else {
                dup2(in_fd, STDIN_FILENO);
                close(in_fd);
            }
        }

        if (!redirect_failed && cmd->output_file != NULL) {
            saved_stdout = dup(STDOUT_FILENO);
            int flags = O_WRONLY | O_CREAT | (cmd->append_output ? O_APPEND : O_TRUNC);
            int out_fd = open(cmd->output_file, flags, 0644);
            if (out_fd < 0) {
                fprintf(stderr, "minish: %s: %s\n", cmd->output_file, strerror(errno));
                redirect_failed = 1;
            } else {
                dup2(out_fd, STDOUT_FILENO);
                close(out_fd);
            }
        }

        int ret = 1;
        if (!redirect_failed) {
            ret = run_builtin(cmd);
        }

        if (saved_stdin != -1) {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
        if (saved_stdout != -1) {
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        return ret;
    }

    int n = pl->num_commands;
    int num_pipes = n - 1;
    int pipefds[2 * MAX_COMMANDS];

    for (int i = 0; i < num_pipes; i++) {
        if (pipe(&pipefds[2 * i]) < 0) {
            perror("minish: pipe");
            for (int j = 0; j < 2 * i; j++) {
                close(pipefds[j]);
            }
            return -1;
        }
    }

    pid_t pids[MAX_COMMANDS];

    for (int i = 0; i < n; i++) {
        command_t* cmd = &pl->commands[i];
        pids[i] = fork();

        if (pids[i] < 0) {
            perror("minish: fork");
            /* Close pipes and clean up */
            for (int j = 0; j < 2 * num_pipes; j++) {
                close(pipefds[j]);
            }
            return -1;
        }

        if (pids[i] == 0) {
            /* Child process: restore default SIGINT */
            signal(SIGINT, SIG_DFL);

            /* Pipe input wiring */
            if (i > 0) {
                if (dup2(pipefds[2 * (i - 1)], STDIN_FILENO) < 0) {
                    perror("minish: dup2 pipe in");
                    _exit(1);
                }
            }

            /* File input redirection (overrides pipe in) */
            if (cmd->input_file != NULL) {
                int in_fd = open(cmd->input_file, O_RDONLY);
                if (in_fd < 0) {
                    fprintf(stderr, "minish: %s: %s\n", cmd->input_file, strerror(errno));
                    _exit(1);
                }
                dup2(in_fd, STDIN_FILENO);
                close(in_fd);
            }

            /* Pipe output wiring */
            if (i < n - 1) {
                if (dup2(pipefds[2 * i + 1], STDOUT_FILENO) < 0) {
                    perror("minish: dup2 pipe out");
                    _exit(1);
                }
            }

            /* File output redirection (overrides pipe out) */
            if (cmd->output_file != NULL) {
                int flags = O_WRONLY | O_CREAT | (cmd->append_output ? O_APPEND : O_TRUNC);
                int out_fd = open(cmd->output_file, flags, 0644);
                if (out_fd < 0) {
                    fprintf(stderr, "minish: %s: %s\n", cmd->output_file, strerror(errno));
                    _exit(1);
                }
                dup2(out_fd, STDOUT_FILENO);
                close(out_fd);
            }

            /* Rigorously close ALL pipe file descriptors in child */
            for (int j = 0; j < 2 * num_pipes; j++) {
                close(pipefds[j]);
            }

            /* Dispatch command */
            if (is_builtin(cmd->argv[0])) {
                int r = run_builtin(cmd);
                _exit(r);
            }

            execvp(cmd->argv[0], cmd->argv);
            fprintf(stderr, "minish: %s: command not found\n", cmd->argv[0]);
            _exit(127);
        }
    }

    /* Rigorously close ALL pipe file descriptors in parent */
    for (int j = 0; j < 2 * num_pipes; j++) {
        close(pipefds[j]);
    }

    if (pl->is_background) {
        printf("[%d] started\n", (int)pids[n - 1]);
        fflush(stdout);
        return 0;
    }

    /* Foreground execution: wait for all pipeline children */
    int final_exit_status = 0;
    for (int i = 0; i < n; i++) {
        int status = 0;
        waitpid(pids[i], &status, 0);
        if (i == n - 1) {
            if (WIFEXITED(status)) {
                final_exit_status = WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                final_exit_status = 128 + WTERMSIG(status);
            }
        }
    }

    return final_exit_status;
}
