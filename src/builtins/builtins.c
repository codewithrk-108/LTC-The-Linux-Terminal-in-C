/*
 * builtins.c - the table of commands implemented inside the shell.
 *
 * To add a builtin: write `int builtin_x(int argc, char **argv)` in a file
 * under src/builtins/, declare it in include/builtins.h, add a row below.
 */
#include <stdio.h>
#include <string.h>

#include "builtins.h"

static const Builtin table[] = {
    {"cd",       builtin_cd,       "cd [dir | ~ | ~/dir | .. | -]"},
    {"pwd",      builtin_pwd,      "pwd"},
    {"echo",     builtin_echo,     "echo [words...]"},
    {"ls",       builtin_ls,       "ls [-a] [-l] [paths...]"},
    {"discover", builtin_discover, "discover [dir] [-d] [-f] [\"name\"]"},
    {"pinfo",    builtin_pinfo,    "pinfo [pid]"},
    {"history",  builtin_history,  "history"},
    {"jobs",     builtin_jobs,     "jobs [-r] [-s]"},
    {"sig",      builtin_sig,      "sig <job> <signal-number>"},
    {"fg",       builtin_fg,       "fg <job>"},
    {"bg",       builtin_bg,       "bg <job>"},
    {"help",     builtin_help,     "help"},
    {"exit",     builtin_exit,     "exit [status]"},
};

#define BUILTIN_COUNT (sizeof table / sizeof table[0])

const Builtin *builtin_find(const char *name)
{
    for (size_t i = 0; i < BUILTIN_COUNT; i++)
        if (strcmp(table[i].name, name) == 0)
            return &table[i];
    return NULL;
}

int builtin_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    printf("Builtin commands:\n");
    for (size_t i = 0; i < BUILTIN_COUNT; i++)
        printf("  %s\n", table[i].usage);
    printf("Anything else is run as a program. Supports ';', '&', '|', '<', '>', '>>'.\n");
    return 0;
}
