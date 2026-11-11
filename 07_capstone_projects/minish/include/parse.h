#ifndef PARSE_H
#define PARSE_H

#define MAX_ARGS 64
#define MAX_COMMANDS 16
#define MAX_LINE_LEN 2048

typedef struct command {
    char*  argv[MAX_ARGS];      /* NULL-terminated argument vector */
    int    argc;                /* Argument count */
    char*  input_file;          /* NULL if stdin not redirected */
    char*  output_file;         /* NULL if stdout not redirected */
    int    append_output;       /* 1 if >>, 0 if > */
} command_t;

typedef struct pipeline {
    command_t commands[MAX_COMMANDS];
    int       num_commands;     /* 1 for simple command, >1 for pipe chain */
    int       is_background;    /* 1 if command line ended in '&' */
} pipeline_t;

int  parse_line(char* line, pipeline_t* pl);
void free_pipeline(pipeline_t* pl);

#endif /* PARSE_H */
