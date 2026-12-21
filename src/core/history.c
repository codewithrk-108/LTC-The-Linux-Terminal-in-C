/*
 * history.c - the last HISTORY_CAPACITY commands, kept in <home>/history.txt.
 */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "history.h"
#include "paths.h"
#include "utils.h"

static char entries[HISTORY_CAPACITY][SHELL_MAX_LINE];
static int count;

static void history_file(char *out, size_t size)
{
    path_join(out, size, paths_home(), HISTORY_FILE);
}

void history_load(void)
{
    char path[SHELL_PATH_MAX];
    history_file(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f)
        return;

    char line[SHELL_MAX_LINE];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = '\0';
        history_add(line);
    }
    fclose(f);
}

void history_add(const char *line)
{
    if (str_is_blank(line))
        return;
    if (count > 0 && strcmp(entries[count - 1], line) == 0)
        return; /* don't store the same command twice in a row */

    if (count == HISTORY_CAPACITY) { /* full: drop the oldest */
        memmove(entries[0], entries[1], (HISTORY_CAPACITY - 1) * sizeof entries[0]);
        count--;
    }
    snprintf(entries[count++], SHELL_MAX_LINE, "%s", line);
}

void history_save(void)
{
    char path[SHELL_PATH_MAX];
    history_file(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    for (int i = 0; i < count; i++)
        fprintf(f, "%s\n", entries[i]);
    fclose(f);
}

void history_print(int shown)
{
    int start = count > shown ? count - shown : 0;
    for (int i = start; i < count; i++)
        printf("%s\n", entries[i]);
}
