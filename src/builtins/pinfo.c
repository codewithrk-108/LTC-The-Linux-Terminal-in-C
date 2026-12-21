/*
 * pinfo.c - process information from /proc (Linux only).
 *
 *   pinfo [pid]      (default: the shell itself)
 *
 * Prints pid, state ('+' when the process is in the terminal's foreground
 * group), virtual memory size and the executable path.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "builtins.h"
#include "config.h"
#include "paths.h"

int builtin_pinfo(int argc, char **argv)
{
    pid_t pid = argc > 1 ? (pid_t)atoi(argv[1]) : getpid();
    if (pid <= 0) {
        fprintf(stderr, "pinfo: invalid pid '%s'\n", argv[1]);
        return 1;
    }

    char path[64];
    snprintf(path, sizeof path, "/proc/%d/status", (int)pid);
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "pinfo: no process with pid %d\n", (int)pid);
        return 1;
    }

    char line[256], state[16] = "?", vm_size[64] = "0";
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "State:", 6) == 0)
            sscanf(line + 6, "%15s", state);
        else if (strncmp(line, "VmSize:", 7) == 0)
            sscanf(line + 7, "%63s", vm_size);
    }
    fclose(f);

    int foreground = isatty(STDIN_FILENO) && getpgid(pid) == tcgetpgrp(STDIN_FILENO);

    printf("pid : %d\n", (int)pid);
    printf("process Status : %s%s\n", state, foreground ? "+" : "");
    printf("memory : %s kB {Virtual Memory}\n", vm_size);

    char exe_link[64], exe[SHELL_PATH_MAX], shown[SHELL_PATH_MAX];
    snprintf(exe_link, sizeof exe_link, "/proc/%d/exe", (int)pid);
    ssize_t len = readlink(exe_link, exe, sizeof exe - 1);
    if (len < 0) {
        printf("executable path : (unavailable)\n");
    } else {
        exe[len] = '\0';
        paths_shorten(exe, shown, sizeof shown);
        printf("executable path : %s\n", shown);
    }
    return 0;
}
