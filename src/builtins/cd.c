/*
 * cd.c - change directory.
 *
 *   cd            -> home (the directory the shell started in)
 *   cd ~ | ~/dir  -> home, or a path under it
 *   cd -          -> the previous directory (and print it)
 *   cd dir | .. | /abs/path
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "builtins.h"
#include "config.h"
#include "paths.h"

static char previous_dir[SHELL_PATH_MAX];
static int has_previous;

int builtin_cd(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "cd: too many arguments\n");
        return 1;
    }

    char target[SHELL_PATH_MAX];
    const char *arg = argc == 2 ? argv[1] : "~";

    if (strcmp(arg, "-") == 0) {
        if (!has_previous) {
            fprintf(stderr, "cd: no previous directory\n");
            return 1;
        }
        snprintf(target, sizeof target, "%s", previous_dir);
        printf("%s\n", target);
    } else {
        paths_expand(arg, target, sizeof target);
    }

    char current[SHELL_PATH_MAX];
    if (!getcwd(current, sizeof current))
        current[0] = '\0';

    if (chdir(target) < 0) {
        fprintf(stderr, "cd: %s: %s\n", arg, strerror(errno));
        return 1;
    }

    snprintf(previous_dir, sizeof previous_dir, "%s", current);
    has_previous = current[0] != '\0';
    return 0;
}
