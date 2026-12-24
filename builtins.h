/* builtins.h - commands that run inside the shell itself. */
#ifndef BUILTINS_H
#define BUILTINS_H

#include "command.h"

int is_builtin(const struct command *cmd);

/* Runs the built-in and returns its exit status.
 * "exit" sets *should_exit instead of killing the process here. */
int run_builtin(const struct command *cmd, int *should_exit);

#endif
