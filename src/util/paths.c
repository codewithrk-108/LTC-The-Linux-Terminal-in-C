/*
 * paths.c - the shell's home directory and '~' expansion.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"
#include "paths.h"

static char home[SHELL_PATH_MAX];

void paths_init(void)
{
    if (!getcwd(home, sizeof home)) {
        const char *env = getenv("HOME");
        snprintf(home, sizeof home, "%s", env ? env : "/");
    }
}

const char *paths_home(void)
{
    return home;
}

void paths_expand(const char *in, char *out, size_t size)
{
    if (in[0] == '~' && (in[1] == '\0' || in[1] == '/'))
        snprintf(out, size, "%s%s", home, in + 1);
    else
        snprintf(out, size, "%s", in);
}

void paths_shorten(const char *in, char *out, size_t size)
{
    size_t len = strlen(home);
    if (strncmp(in, home, len) == 0 && (in[len] == '\0' || in[len] == '/'))
        snprintf(out, size, "~%s", in + len);
    else
        snprintf(out, size, "%s", in);
}

void path_join(char *out, size_t size, const char *dir, const char *name)
{
    size_t len = strlen(dir);
    const char *sep = (len > 0 && dir[len - 1] == '/') ? "" : "/";
    snprintf(out, size, "%s%s%s", dir, sep, name);
}
