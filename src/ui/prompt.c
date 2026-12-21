/*
 * prompt.c - prints "user@host:~/dir$ ", plus "took Ns" after slow commands.
 */
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"
#include "paths.h"
#include "prompt.h"

static long last_duration;

void prompt_set_last_duration(long seconds)
{
    last_duration = seconds;
}

static const char *current_user(void)
{
    const char *user = getenv("USER");
    if (user)
        return user;
    struct passwd *pw = getpwuid(getuid());
    return pw ? pw->pw_name : "user";
}

void prompt_print(void)
{
    char host[256] = "localhost";
    gethostname(host, sizeof host);
    host[sizeof host - 1] = '\0';
    char *dot = strchr(host, '.');
    if (dot)
        *dot = '\0';

    char cwd[SHELL_PATH_MAX], shown[SHELL_PATH_MAX];
    if (!getcwd(cwd, sizeof cwd))
        snprintf(cwd, sizeof cwd, "?");
    paths_shorten(cwd, shown, sizeof shown);

    char took[32] = "";
    if (last_duration > 0)
        snprintf(took, sizeof took, " took %lds", last_duration);
    last_duration = 0;

    printf(COLOR_BOLD COLOR_YELLOW "%s@%s" COLOR_RESET COLOR_BOLD ":" COLOR_CYAN
           "%s%s" COLOR_RESET "$ ",
           current_user(), host, shown, took);
    fflush(stdout);
}
