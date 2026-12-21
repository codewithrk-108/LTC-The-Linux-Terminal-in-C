/*
 * executor.h - runs a parsed pipeline (builtins, programs, pipes, I/O).
 */
#ifndef LTC_EXECUTOR_H
#define LTC_EXECUTOR_H

#include "parser.h"

/*
 * Runs `p` in the foreground (waiting for it) or in the background
 * (registering it as a job). A single builtin in the foreground runs inside
 * the shell itself so that commands like `cd` can change the shell's state.
 */
void execute_pipeline(Pipeline *p, int background);

#endif
