/*
 * discover.c - a small `find`.
 *
 *   discover [dir] [-d] [-f] ["name"]
 *
 *   -d       only directories      -f   only files      (default: both)
 *   "name"   only entries called exactly `name` (note the quotes)
 *
 * Paths are printed relative to `dir` as the user typed it (e.g. ~/src/x).
 * Hidden entries (starting with '.') are skipped.
 */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "builtins.h"
#include "config.h"
#include "paths.h"
#include "utils.h"

typedef struct {
    int dirs;           /* print directories */
    int files;          /* print files       */
    const char *target; /* exact name to look for, or NULL */
} DiscoverOptions;

static int should_print(const DiscoverOptions *opt, const char *name, int is_dir)
{
    if (opt->target && strcmp(name, opt->target) != 0)
        return 0;
    return is_dir ? opt->dirs : opt->files;
}

/* Walks `fs_path` recursively; prints using `shown_path`. Returns matches. */
static int walk(const char *fs_path, const char *shown_path, const DiscoverOptions *opt)
{
    char **names;
    int count = dir_list_sorted(fs_path, 0, &names);
    if (count < 0)
        return 0;

    int printed = 0;
    for (int i = 0; i < count; i++) {
        char child_fs[SHELL_PATH_MAX], child_shown[SHELL_PATH_MAX];
        path_join(child_fs, sizeof child_fs, fs_path, names[i]);
        path_join(child_shown, sizeof child_shown, shown_path, names[i]);

        struct stat st;
        if (lstat(child_fs, &st) < 0) /* lstat: never follow symlink loops */
            continue;
        int is_dir = S_ISDIR(st.st_mode);

        if (should_print(opt, names[i], is_dir)) {
            printf("%s\n", child_shown);
            printed++;
        }
        if (is_dir)
            printed += walk(child_fs, child_shown, opt);
    }
    dir_list_free(names, count);
    return printed;
}

int builtin_discover(int argc, char **argv)
{
    DiscoverOptions opt = {0, 0, NULL};
    const char *dir = NULL;
    char target[SHELL_PATH_MAX];

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-d") == 0) {
            opt.dirs = 1;
        } else if (strcmp(arg, "-f") == 0) {
            opt.files = 1;
        } else if (arg[0] == '-') {
            fprintf(stderr, "discover: invalid flag '%s'\n", arg);
            return 1;
        } else if (arg[0] == '"') { /* "name": strip the quotes */
            snprintf(target, sizeof target, "%s", arg + 1);
            size_t len = strlen(target);
            if (len > 0 && target[len - 1] == '"')
                target[len - 1] = '\0';
            opt.target = target;
        } else if (!dir) {
            dir = arg;
        } else {
            fprintf(stderr, "discover: only one directory may be given\n");
            return 1;
        }
    }
    if (!opt.dirs && !opt.files)
        opt.dirs = opt.files = 1;
    if (!dir)
        dir = ".";

    char fs_dir[SHELL_PATH_MAX];
    paths_expand(dir, fs_dir, sizeof fs_dir);

    struct stat st;
    if (stat(fs_dir, &st) < 0) {
        fprintf(stderr, "discover: '%s': Not Found\n", dir);
        return 1;
    }
    if (!S_ISDIR(st.st_mode)) { /* a plain file: just echo it back */
        printf("%s\n", dir);
        return 0;
    }

    if (!opt.target && opt.dirs)
        printf("%s\n", dir);
    int found = walk(fs_dir, dir, &opt);

    if (opt.target && found == 0) {
        printf("Not Found\n");
        return 1;
    }
    return 0;
}
