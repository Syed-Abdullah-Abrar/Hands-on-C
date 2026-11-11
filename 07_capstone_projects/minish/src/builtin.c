#include "builtin.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int builtin_cd(int argc, char** argv);
static int builtin_pwd(int argc, char** argv);
static int builtin_exit(int argc, char** argv);
static int builtin_help(int argc, char** argv);

int is_builtin(const char* cmd) {
    if (cmd == NULL) {
        return 0;
    }
    return (strcmp(cmd, "cd") == 0 ||
            strcmp(cmd, "pwd") == 0 ||
            strcmp(cmd, "exit") == 0 ||
            strcmp(cmd, "help") == 0);
}

static int builtin_cd(int argc, char** argv) {
    const char* target_dir = NULL;
    if (argc <= 1) {
        target_dir = getenv("HOME");
        if (target_dir == NULL) {
            target_dir = "/";
        }
    } else {
        target_dir = argv[1];
    }

    if (chdir(target_dir) != 0) {
        fprintf(stderr, "minish: cd: %s: No such file or directory\n", target_dir);
        return 1;
    }

    char cwd_buf[PATH_MAX];
    if (getcwd(cwd_buf, sizeof(cwd_buf)) != NULL) {
        setenv("PWD", cwd_buf, 1);
    }
    return 0;
}

static int builtin_pwd(int argc, char** argv) {
    (void)argc;
    (void)argv;
    char cwd_buf[PATH_MAX];
    if (getcwd(cwd_buf, sizeof(cwd_buf)) != NULL) {
        printf("%s\n", cwd_buf);
        fflush(stdout);
        return 0;
    }
    perror("minish: pwd");
    return 1;
}

static int builtin_exit(int argc, char** argv) {
    int exit_code = 0;
    if (argc > 1) {
        char* endptr = NULL;
        long val = strtol(argv[1], &endptr, 10);
        if (*endptr != '\0') {
            fprintf(stderr, "minish: exit: %s: numeric argument required\n", argv[1]);
            exit_code = 2;
        } else {
            exit_code = (int)val;
        }
    }
    exit(exit_code);
    return exit_code;
}

static int builtin_help(int argc, char** argv) {
    (void)argc;
    (void)argv;
    printf("minish - Lightweight Unix Shell\n");
    printf("Built-in commands:\n");
    printf("  cd [dir]     Change the current directory\n");
    printf("  pwd          Print current working directory\n");
    printf("  help         Display this help menu\n");
    printf("  exit [code]  Exit the shell with status code\n");
    printf("Features: pipelines (|), redirects (<, >, >>), and background jobs (&).\n");
    fflush(stdout);
    return 0;
}

int run_builtin(command_t* cmd) {
    if (cmd == NULL || cmd->argc == 0) {
        return 0;
    }
    if (strcmp(cmd->argv[0], "cd") == 0) {
        return builtin_cd(cmd->argc, cmd->argv);
    }
    if (strcmp(cmd->argv[0], "pwd") == 0) {
        return builtin_pwd(cmd->argc, cmd->argv);
    }
    if (strcmp(cmd->argv[0], "exit") == 0) {
        return builtin_exit(cmd->argc, cmd->argv);
    }
    if (strcmp(cmd->argv[0], "help") == 0) {
        return builtin_help(cmd->argc, cmd->argv);
    }
    return 1;
}
