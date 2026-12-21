/*
 * autocomplete.c - TAB completion of the last word on the line.
 *
 * "cat src/ma<TAB>" looks in "src/" for names starting with "ma".
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "autocomplete.h"
#include "config.h"
#include "paths.h"
#include "utils.h"

/* Length of the longest prefix shared by all `count` names. */
static size_t common_prefix_length(char **names, int count)
{
    size_t len = strlen(names[0]);
    for (int i = 1; i < count; i++) {
        size_t k = 0;
        while (k < len && names[i][k] == names[0][k])
            k++;
        len = k;
    }
    return len;
}

/* Keeps only names starting with `prefix` (and never "." or ".."). */
static int keep_matches(char **names, int count, const char *prefix)
{
    size_t plen = strlen(prefix);
    int kept = 0;
    for (int i = 0; i < count; i++) {
        int dots = strcmp(names[i], ".") == 0 || strcmp(names[i], "..") == 0;
        if (dots || strncmp(names[i], prefix, plen) != 0) {
            free(names[i]);
            continue;
        }
        names[kept++] = names[i];
    }
    return kept;
}

size_t autocomplete_line(char *line, size_t size, int *listed)
{
    *listed = 0;
    size_t len = strlen(line);

    /* The word being completed starts after the last space. */
    char *word = line + len;
    while (word > line && !isspace((unsigned char)word[-1]))
        word--;

    /* Split it into the directory to search and the name prefix. */
    char dir[SHELL_PATH_MAX];
    const char *prefix;
    char *slash = strrchr(word, '/');
    if (slash) {
        snprintf(dir, sizeof dir, "%.*s", (int)(slash - word + 1), word);
        prefix = slash + 1;
    } else {
        snprintf(dir, sizeof dir, ".");
        prefix = word;
    }
    char dir_path[SHELL_PATH_MAX];
    paths_expand(dir, dir_path, sizeof dir_path);

    char **names;
    int count = dir_list_sorted(dir_path, prefix[0] == '.', &names);
    if (count < 0)
        return 0;
    count = keep_matches(names, count, prefix);
    if (count == 0) {
        free(names);
        return 0;
    }

    char completion[SHELL_PATH_MAX];
    if (count == 1) {
        char full[SHELL_PATH_MAX];
        struct stat st;
        path_join(full, sizeof full, dir_path, names[0]);
        int is_dir = stat(full, &st) == 0 && S_ISDIR(st.st_mode);
        snprintf(completion, sizeof completion, "%s%s", names[0], is_dir ? "/" : " ");
    } else {
        putchar('\n');
        for (int i = 0; i < count; i++)
            printf("%s\n", names[i]);
        *listed = 1;
        snprintf(completion, sizeof completion, "%.*s",
                 (int)common_prefix_length(names, count), names[0]);
    }
    dir_list_free(names, count);

    const char *extra = completion + strlen(prefix);
    size_t added = strlen(extra);
    if (len + added >= size)
        return 0;
    memcpy(line + len, extra, added + 1);
    return added;
}
