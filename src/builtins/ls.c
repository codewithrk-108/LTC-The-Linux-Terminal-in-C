/*
 * ls.c - list directory contents.
 *
 *   ls [-a] [-l] [paths...]     (-la, -al, and any flag/path order work)
 *
 * Directories are blue, executables green, symlinks cyan (only when
 * writing to a terminal). Names are sorted case-insensitively.
 */
#include <errno.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "builtins.h"
#include "config.h"
#include "paths.h"
#include "utils.h"

typedef struct {
    int show_hidden; /* -a */
    int long_format; /* -l */
} LsOptions;

/* ---- formatting ------------------------------------------------------- */

static void format_permissions(mode_t mode, char out[11])
{
    static const mode_t bits[9] = {S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP, S_IWGRP,
                                   S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH};
    out[0] = S_ISDIR(mode) ? 'd' : S_ISLNK(mode) ? 'l' : '-';
    for (int i = 0; i < 9; i++)
        out[i + 1] = (mode & bits[i]) ? "rwxrwxrwx"[i] : '-';
    out[10] = '\0';
}

static const char *name_color(mode_t mode)
{
    if (!isatty(STDOUT_FILENO))
        return "";
    if (S_ISDIR(mode))
        return COLOR_BOLD COLOR_BLUE;
    if (S_ISLNK(mode))
        return COLOR_BOLD COLOR_CYAN;
    if (mode & S_IXUSR)
        return COLOR_BOLD COLOR_GREEN;
    return "";
}

static void print_name(const char *name, mode_t mode)
{
    const char *color = name_color(mode);
    if (*color)
        printf("%s%s%s", color, name, COLOR_RESET);
    else
        fputs(name, stdout);
}

/* One `ls -l` line: permissions, links, owner, group, size, date, name. */
static void print_long(const char *name, const struct stat *st)
{
    char perms[11];
    format_permissions(st->st_mode, perms);

    char owner[64], group[64];
    struct passwd *pw = getpwuid(st->st_uid);
    struct group *gr = getgrgid(st->st_gid);
    if (pw)
        snprintf(owner, sizeof owner, "%s", pw->pw_name);
    else
        snprintf(owner, sizeof owner, "%u", (unsigned)st->st_uid);
    if (gr)
        snprintf(group, sizeof group, "%s", gr->gr_name);
    else
        snprintf(group, sizeof group, "%u", (unsigned)st->st_gid);

    char date[32];
    strftime(date, sizeof date, "%b %e %H:%M", localtime(&st->st_mtime));

    printf("%s %3lu %-10s %-10s %8lld %s ", perms, (unsigned long)st->st_nlink,
           owner, group, (long long)st->st_size, date);
    print_name(name, st->st_mode);
    putchar('\n');
}

static void print_entry(const char *name, const struct stat *st, const LsOptions *opt)
{
    if (opt->long_format) {
        print_long(name, st);
    } else {
        print_name(name, st->st_mode);
        fputs("  ", stdout);
    }
}

/* ---- listing ---------------------------------------------------------- */

static void list_directory(const char *dir, const LsOptions *opt)
{
    char **names;
    int count = dir_list_sorted(dir, opt->show_hidden, &names);
    if (count < 0) {
        fprintf(stderr, "ls: cannot open directory '%s': %s\n", dir, strerror(errno));
        return;
    }

    char path[SHELL_PATH_MAX];
    struct stat st;

    if (opt->long_format) { /* "total" is in 1K blocks, like GNU ls */
        long long blocks = 0;
        for (int i = 0; i < count; i++) {
            path_join(path, sizeof path, dir, names[i]);
            if (lstat(path, &st) == 0)
                blocks += st.st_blocks;
        }
        printf("total %lld\n", blocks / 2);
    }

    for (int i = 0; i < count; i++) {
        path_join(path, sizeof path, dir, names[i]);
        if (lstat(path, &st) == 0)
            print_entry(names[i], &st, opt);
    }
    if (!opt->long_format && count > 0)
        putchar('\n');

    dir_list_free(names, count);
}

/* Reads "-a", "-l", "-la", ... Returns -1 on an unknown flag. */
static int parse_flag(const char *arg, LsOptions *opt)
{
    for (const char *c = arg + 1; *c; c++) {
        if (*c == 'a')
            opt->show_hidden = 1;
        else if (*c == 'l')
            opt->long_format = 1;
        else {
            fprintf(stderr, "ls: invalid option -- '%c'\n", *c);
            return -1;
        }
    }
    return 0;
}

int builtin_ls(int argc, char **argv)
{
    LsOptions opt = {0, 0};
    char *targets[SHELL_MAX_ARGS];
    int target_count = 0;
    char current_dir[] = ".";

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] != '\0') {
            if (parse_flag(argv[i], &opt) < 0)
                return 1;
        } else {
            targets[target_count++] = argv[i];
        }
    }
    if (target_count == 0)
        targets[target_count++] = current_dir;
    qsort(targets, target_count, sizeof targets[0], str_ci_compare);

    int status = 0;
    for (int i = 0; i < target_count; i++) {
        char path[SHELL_PATH_MAX];
        struct stat st;
        paths_expand(targets[i], path, sizeof path);

        if (stat(path, &st) < 0 && lstat(path, &st) < 0) {
            fprintf(stderr, "ls: cannot access '%s': No such file or directory\n", targets[i]);
            status = 1;
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            if (target_count > 1)
                printf("%s:\n", targets[i]);
            list_directory(path, &opt);
            if (target_count > 1 && i + 1 < target_count)
                putchar('\n');
        } else {
            print_entry(targets[i], &st, &opt);
            if (!opt.long_format)
                putchar('\n');
        }
    }
    return status;
}
