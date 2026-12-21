/*
 * utils.c - small string and directory helpers.
 */
#include <ctype.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "utils.h"

int str_is_blank(const char *s)
{
    for (; *s; s++)
        if (!isspace((unsigned char)*s))
            return 0;
    return 1;
}

char *str_trim(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1]))
        end--;
    *end = '\0';
    return s;
}

int str_ci_compare(const void *a, const void *b)
{
    const char *x = *(const char *const *)a;
    const char *y = *(const char *const *)b;
    int c = strcasecmp(x, y);
    return c ? c : strcmp(x, y);
}

int dir_list_sorted(const char *path, int include_hidden, char ***out)
{
    DIR *dir = opendir(path);
    if (!dir)
        return -1;

    int count = 0, capacity = 64;
    char **names = malloc(capacity * sizeof *names);
    if (!names) {
        closedir(dir);
        return -1;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!include_hidden && entry->d_name[0] == '.')
            continue;
        if (count == capacity) {
            char **bigger = realloc(names, 2 * capacity * sizeof *names);
            if (!bigger)
                break;
            names = bigger;
            capacity *= 2;
        }
        names[count] = strdup(entry->d_name);
        if (names[count])
            count++;
    }
    closedir(dir);

    qsort(names, count, sizeof *names, str_ci_compare);
    *out = names;
    return count;
}

void dir_list_free(char **names, int count)
{
    for (int i = 0; i < count; i++)
        free(names[i]);
    free(names);
}
