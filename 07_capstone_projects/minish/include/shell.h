#ifndef SHELL_H
#define SHELL_H

#include "parse.h"

int  shell_execute_pipeline(pipeline_t* pl);
void shell_reap_zombies(void);
void shell_init_signals(void);

#endif /* SHELL_H */
