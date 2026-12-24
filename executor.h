/* executor.h - runs a parsed command line. */
#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "command.h"

/* Executes the line and updates last_status.
 * Sets *should_exit when the user runs "exit". */
void execute_line(const struct line *line, int *should_exit);

#endif
