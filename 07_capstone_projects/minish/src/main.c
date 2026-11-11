#include "shell.h"
#include "parse.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int run_script(FILE* stream, int is_interactive) {
    char line[MAX_LINE_LEN];
    int last_status = 0;

    while (1) {
        shell_reap_zombies();

        if (is_interactive) {
            printf("minish$ ");
            fflush(stdout);
        }

        if (fgets(line, sizeof(line), stream) == NULL) {
            if (is_interactive) {
                printf("\n");
            }
            break;
        }

        pipeline_t pl;
        int parse_res = parse_line(line, &pl);
        if (parse_res == 0 && pl.num_commands > 0) {
            last_status = shell_execute_pipeline(&pl);
        } else if (parse_res < 0) {
            last_status = 2; /* Syntax error status */
        }
        free_pipeline(&pl);
    }

    return last_status;
}

int main(int argc, char** argv) {
    shell_init_signals();

    if (argc >= 3 && strcmp(argv[1], "-c") == 0) {
        pipeline_t pl;
        char cmd_buf[MAX_LINE_LEN];
        strncpy(cmd_buf, argv[2], sizeof(cmd_buf) - 1);
        cmd_buf[sizeof(cmd_buf) - 1] = '\0';

        int res = parse_line(cmd_buf, &pl);
        int status = 0;
        if (res == 0 && pl.num_commands > 0) {
            status = shell_execute_pipeline(&pl);
        } else if (res < 0) {
            status = 2;
        }
        free_pipeline(&pl);
        return status;
    }

    if (argc >= 2) {
        FILE* fp = fopen(argv[1], "r");
        if (fp == NULL) {
            fprintf(stderr, "minish: %s: No such file or directory\n", argv[1]);
            return 1;
        }
        int status = run_script(fp, 0);
        fclose(fp);
        return status;
    }

    int interactive = isatty(STDIN_FILENO);
    return run_script(stdin, interactive);
}
