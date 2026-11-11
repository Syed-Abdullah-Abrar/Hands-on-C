#include "parse.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum {
    TOK_WORD,
    TOK_PIPE,
    TOK_IN_REDIR,
    TOK_OUT_REDIR,
    TOK_APPEND_REDIR,
    TOK_BG
} token_type_t;

typedef struct {
    char*        text;
    token_type_t type;
} token_t;

#define MAX_TOKENS 256

static char* my_strdup(const char* s) {
    size_t len = strlen(s);
    char* copy = (char*)malloc(len + 1);
    if (copy != NULL) {
        memcpy(copy, s, len + 1);
    }
    return copy;
}

static void free_tokens(token_t* tokens, int count) {
    for (int i = 0; i < count; i++) {
        if (tokens[i].text != NULL) {
            free(tokens[i].text);
            tokens[i].text = NULL;
        }
    }
}

int parse_line(char* line, pipeline_t* pl) {
    if (line == NULL || pl == NULL) {
        return -1;
    }

    memset(pl, 0, sizeof(*pl));

    token_t tokens[MAX_TOKENS];
    int num_tokens = 0;
    const char* p = line;

    while (*p != '\0') {
        /* Skip leading whitespace */
        while (*p != '\0' && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        if (num_tokens >= MAX_TOKENS) {
            fprintf(stderr, "minish: command exceeds token limit\n");
            free_tokens(tokens, num_tokens);
            return -1;
        }

        /* Check for metacharacters */
        if (*p == '|') {
            tokens[num_tokens].type = TOK_PIPE;
            tokens[num_tokens].text = my_strdup("|");
            num_tokens++;
            p++;
            continue;
        }
        if (*p == '&') {
            tokens[num_tokens].type = TOK_BG;
            tokens[num_tokens].text = my_strdup("&");
            num_tokens++;
            p++;
            continue;
        }
        if (*p == '<') {
            tokens[num_tokens].type = TOK_IN_REDIR;
            tokens[num_tokens].text = my_strdup("<");
            num_tokens++;
            p++;
            continue;
        }
        if (*p == '>') {
            if (*(p + 1) == '>') {
                tokens[num_tokens].type = TOK_APPEND_REDIR;
                tokens[num_tokens].text = my_strdup(">>");
                num_tokens++;
                p += 2;
            } else {
                tokens[num_tokens].type = TOK_OUT_REDIR;
                tokens[num_tokens].text = my_strdup(">");
                num_tokens++;
                p++;
            }
            continue;
        }

        /* Scan word/argument token with quote support */
        char word_buf[MAX_LINE_LEN];
        size_t word_len = 0;

        while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' &&
               *p != '|' && *p != '&' && *p != '<' && *p != '>') {
            if (*p == '\'') {
                p++; /* Skip opening single quote */
                while (*p != '\'' && *p != '\0') {
                    if (word_len + 1 < MAX_LINE_LEN) {
                        word_buf[word_len++] = *p;
                    }
                    p++;
                }
                if (*p == '\0') {
                    fprintf(stderr, "minish: syntax error: unclosed single quote\n");
                    free_tokens(tokens, num_tokens);
                    return -1;
                }
                p++; /* Skip closing single quote */
            } else if (*p == '"') {
                p++; /* Skip opening double quote */
                while (*p != '"' && *p != '\0') {
                    if (word_len + 1 < MAX_LINE_LEN) {
                        word_buf[word_len++] = *p;
                    }
                    p++;
                }
                if (*p == '\0') {
                    fprintf(stderr, "minish: syntax error: unclosed double quote\n");
                    free_tokens(tokens, num_tokens);
                    return -1;
                }
                p++; /* Skip closing double quote */
            } else {
                if (word_len + 1 < MAX_LINE_LEN) {
                    word_buf[word_len++] = *p;
                }
                p++;
            }
        }

        word_buf[word_len] = '\0';
        tokens[num_tokens].type = TOK_WORD;
        tokens[num_tokens].text = my_strdup(word_buf);
        num_tokens++;
    }

    if (num_tokens == 0) {
        return 0;
    }

    /* Check for trailing background operator */
    if (tokens[num_tokens - 1].type == TOK_BG) {
        pl->is_background = 1;
        free(tokens[num_tokens - 1].text);
        tokens[num_tokens - 1].text = NULL;
        num_tokens--;
    }

    if (num_tokens == 0) {
        return 0;
    }

    /* Build command pipeline */
    int cmd_idx = 0;
    pl->num_commands = 1;
    command_t* curr_cmd = &pl->commands[cmd_idx];

    for (int i = 0; i < num_tokens; i++) {
        if (tokens[i].type == TOK_PIPE) {
            if (curr_cmd->argc == 0) {
                fprintf(stderr, "minish: syntax error near unexpected token '|'\n");
                free_tokens(tokens, num_tokens);
                free_pipeline(pl);
                return -1;
            }
            cmd_idx++;
            if (cmd_idx >= MAX_COMMANDS) {
                fprintf(stderr, "minish: pipeline stage limit exceeded\n");
                free_tokens(tokens, num_tokens);
                free_pipeline(pl);
                return -1;
            }
            pl->num_commands++;
            curr_cmd = &pl->commands[cmd_idx];
        } else if (tokens[i].type == TOK_IN_REDIR) {
            i++;
            if (i >= num_tokens || tokens[i].type != TOK_WORD) {
                fprintf(stderr, "minish: syntax error: missing file for input redirection '<'\n");
                free_tokens(tokens, num_tokens);
                free_pipeline(pl);
                return -1;
            }
            if (curr_cmd->input_file != NULL) {
                free(curr_cmd->input_file);
            }
            curr_cmd->input_file = my_strdup(tokens[i].text);
        } else if (tokens[i].type == TOK_OUT_REDIR) {
            i++;
            if (i >= num_tokens || tokens[i].type != TOK_WORD) {
                fprintf(stderr, "minish: syntax error: missing file for output redirection '>'\n");
                free_tokens(tokens, num_tokens);
                free_pipeline(pl);
                return -1;
            }
            if (curr_cmd->output_file != NULL) {
                free(curr_cmd->output_file);
            }
            curr_cmd->output_file = my_strdup(tokens[i].text);
            curr_cmd->append_output = 0;
        } else if (tokens[i].type == TOK_APPEND_REDIR) {
            i++;
            if (i >= num_tokens || tokens[i].type != TOK_WORD) {
                fprintf(stderr, "minish: syntax error: missing file for output redirection '>>'\n");
                free_tokens(tokens, num_tokens);
                free_pipeline(pl);
                return -1;
            }
            if (curr_cmd->output_file != NULL) {
                free(curr_cmd->output_file);
            }
            curr_cmd->output_file = my_strdup(tokens[i].text);
            curr_cmd->append_output = 1;
        } else if (tokens[i].type == TOK_BG) {
            fprintf(stderr, "minish: syntax error near unexpected token '&'\n");
            free_tokens(tokens, num_tokens);
            free_pipeline(pl);
            return -1;
        } else {
            /* TOK_WORD */
            if (curr_cmd->argc < MAX_ARGS - 1) {
                curr_cmd->argv[curr_cmd->argc] = my_strdup(tokens[i].text);
                curr_cmd->argc++;
                curr_cmd->argv[curr_cmd->argc] = NULL;
            }
        }
    }

    if (curr_cmd->argc == 0) {
        fprintf(stderr, "minish: syntax error near unexpected token '|'\n");
        free_tokens(tokens, num_tokens);
        free_pipeline(pl);
        return -1;
    }

    free_tokens(tokens, num_tokens);
    return 0;
}

void free_pipeline(pipeline_t* pl) {
    if (pl == NULL) {
        return;
    }
    for (int i = 0; i < pl->num_commands; i++) {
        command_t* cmd = &pl->commands[i];
        for (int j = 0; j < cmd->argc; j++) {
            if (cmd->argv[j] != NULL) {
                free(cmd->argv[j]);
                cmd->argv[j] = NULL;
            }
        }
        cmd->argc = 0;
        if (cmd->input_file != NULL) {
            free(cmd->input_file);
            cmd->input_file = NULL;
        }
        if (cmd->output_file != NULL) {
            free(cmd->output_file);
            cmd->output_file = NULL;
        }
    }
    pl->num_commands = 0;
    pl->is_background = 0;
}
