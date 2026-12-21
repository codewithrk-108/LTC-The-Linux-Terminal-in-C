/*
 * basic.c - the one-liner builtins: pwd, echo, history, exit.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "builtins.h"
#include "config.h"
#include "history.h"

int builtin_pwd(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    char cwd[SHELL_PATH_MAX];
    if (!getcwd(cwd, sizeof cwd)) {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}

/* Prints the arguments separated by single spaces (extra spaces/tabs collapse). */
int builtin_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; i++)
        printf("%s%s", argv[i], i + 1 < argc ? " " : "");
    putchar('\n');
    return 0;
}

int builtin_history(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    history_print(HISTORY_SHOWN);
    return 0;
}

int builtin_exit(int argc, char **argv)
{
    exit(argc > 1 ? atoi(argv[1]) : 0);
}
