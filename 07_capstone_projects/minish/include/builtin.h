#ifndef BUILTIN_H
#define BUILTIN_H

#include "parse.h"

int is_builtin(const char* cmd);
int run_builtin(command_t* cmd);

#endif /* BUILTIN_H */
