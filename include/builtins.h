/*
 * builtins.h - commands implemented inside the shell.
 *
 * Every builtin has the same signature as main(): it receives the
 * already-split arguments and returns 0 on success.
 */
#ifndef LTC_BUILTINS_H
#define LTC_BUILTINS_H

typedef int (*builtin_fn)(int argc, char **argv);

typedef struct {
    const char *name;
    builtin_fn run;
    const char *usage;
} Builtin;

/* Returns the builtin called `name`, or NULL if it is an external program. */
const Builtin *builtin_find(const char *name);

/* builtins/basic.c */
int builtin_pwd(int argc, char **argv);
int builtin_echo(int argc, char **argv);
int builtin_history(int argc, char **argv);
int builtin_exit(int argc, char **argv);

/* builtins/cd.c */
int builtin_cd(int argc, char **argv);

/* builtins/ls.c */
int builtin_ls(int argc, char **argv);

/* builtins/discover.c */
int builtin_discover(int argc, char **argv);

/* builtins/pinfo.c */
int builtin_pinfo(int argc, char **argv);

/* builtins/job_control.c */
int builtin_jobs(int argc, char **argv);
int builtin_sig(int argc, char **argv);
int builtin_fg(int argc, char **argv);
int builtin_bg(int argc, char **argv);

/* builtins/builtins.c */
int builtin_help(int argc, char **argv);

#endif
