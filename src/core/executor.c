/*
 * executor.c - runs parsed pipelines.
 *
 *   single builtin, foreground  -> runs inside the shell (cd must!)
 *   anything else               -> one child process per command, all in
 *                                  one process group, connected by pipes
 *   foreground                  -> wait for it (jobs_wait_foreground)
 *   background ('&')            -> add it to the job table and return
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "builtins.h"
#include "executor.h"
#include "jobs.h"
#include "prompt.h"
#include "signals.h"

/* ---- redirection ------------------------------------------------------ */

/* Opens the command's "< in" and "> out" files; -1 means "none". */
static int open_redirections(const Command *cmd, int *in_fd, int *out_fd)
{
    *in_fd = *out_fd = -1;

    if (cmd->input_file) {
        *in_fd = open(cmd->input_file, O_RDONLY);
        if (*in_fd < 0) {
            fprintf(stderr, "ltc: %s: %s\n", cmd->input_file, strerror(errno));
            return -1;
        }
    }
    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        *out_fd = open(cmd->output_file, flags, 0644);
        if (*out_fd < 0) {
            fprintf(stderr, "ltc: %s: %s\n", cmd->output_file, strerror(errno));
            if (*in_fd >= 0)
                close(*in_fd);
            return -1;
        }
    }
    return 0;
}

/* Makes `fd` become `target` (0 = stdin, 1 = stdout). */
static void move_fd(int fd, int target)
{
    if (fd >= 0 && fd != target) {
        dup2(fd, target);
        close(fd);
    }
}

/* ---- builtins inside the shell ---------------------------------------- */

static void run_builtin_here(const Builtin *builtin, Command *cmd)
{
    int in_fd, out_fd;
    if (open_redirections(cmd, &in_fd, &out_fd) < 0)
        return;

    /* Remember the real stdin/stdout so we can put them back afterwards. */
    fflush(stdout);
    int saved_in = in_fd >= 0 ? dup(STDIN_FILENO) : -1;
    int saved_out = out_fd >= 0 ? dup(STDOUT_FILENO) : -1;
    move_fd(in_fd, STDIN_FILENO);
    move_fd(out_fd, STDOUT_FILENO);

    builtin->run(cmd->argc, cmd->argv);

    fflush(stdout);
    move_fd(saved_in, STDIN_FILENO);
    move_fd(saved_out, STDOUT_FILENO);
}

/* ---- child processes -------------------------------------------------- */

/* Runs in the forked child: never returns. */
static void exec_in_child(Command *cmd)
{
    signals_reset_for_child();

    int in_fd, out_fd;
    if (open_redirections(cmd, &in_fd, &out_fd) < 0)
        _exit(1);
    move_fd(in_fd, STDIN_FILENO); /* explicit files win over pipes */
    move_fd(out_fd, STDOUT_FILENO);

    const Builtin *builtin = builtin_find(cmd->argv[0]);
    if (builtin) { /* e.g. `ls | wc -l` uses our own ls */
        int status = builtin->run(cmd->argc, cmd->argv);
        fflush(stdout);
        _exit(status);
    }

    execvp(cmd->argv[0], cmd->argv);
    if (errno == ENOENT)
        fprintf(stderr, "ltc: %s: command not found\n", cmd->argv[0]);
    else
        fprintf(stderr, "ltc: %s: %s\n", cmd->argv[0], strerror(errno));
    _exit(127);
}

/*
 * Forks one child per command, wiring stdout of each into stdin of the
 * next. Returns how many were started; `*pgid` receives their group id.
 */
static int launch(Pipeline *p, int background, pid_t *pgid)
{
    int launched = 0;
    int prev_read = -1; /* read end of the previous command's pipe */
    *pgid = 0;

    for (int i = 0; i < p->count; i++) {
        int pipe_fd[2] = {-1, -1};
        int is_last = (i == p->count - 1);
        if (!is_last && pipe(pipe_fd) < 0) {
            perror("ltc: pipe");
            break;
        }

        fflush(stdout);
        pid_t pid = fork();
        if (pid < 0) {
            perror("ltc: fork");
            if (!is_last) {
                close(pipe_fd[0]);
                close(pipe_fd[1]);
            }
            break;
        }

        if (pid == 0) {
            setpgid(0, *pgid); /* first child starts a new group */
            if (!background && isatty(STDIN_FILENO))
                tcsetpgrp(STDIN_FILENO, getpgrp());
            if (prev_read >= 0)
                move_fd(prev_read, STDIN_FILENO);
            if (!is_last) {
                close(pipe_fd[0]);
                move_fd(pipe_fd[1], STDOUT_FILENO);
            }
            exec_in_child(&p->cmds[i]);
        }

        if (*pgid == 0)
            *pgid = pid;
        setpgid(pid, *pgid); /* also done here to avoid a race */
        launched++;

        if (prev_read >= 0)
            close(prev_read);
        if (!is_last)
            close(pipe_fd[1]);
        prev_read = pipe_fd[0];
    }

    if (prev_read >= 0)
        close(prev_read);
    return launched;
}

/* ---- entry point ------------------------------------------------------ */

void execute_pipeline(Pipeline *p, int background)
{
    if (p->count == 1 && !background) {
        const Builtin *builtin = builtin_find(p->cmds[0].argv[0]);
        if (builtin) {
            run_builtin_here(builtin, &p->cmds[0]);
            return;
        }
    }

    /* Hold SIGCHLD until the job is registered, so a fast child that exits
     * right away is still reaped and reported by the handler. */
    sigset_t block, old;
    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    sigprocmask(SIG_BLOCK, &block, &old);

    time_t start = time(NULL);
    pid_t pgid;
    int launched = launch(p, background, &pgid);

    if (launched > 0 && background) {
        int number = jobs_add(pgid, launched, p->text, 0);
        printf("[%d] %d\n", number, (int)pgid);
    }
    sigprocmask(SIG_SETMASK, &old, NULL);

    if (launched > 0 && !background) {
        jobs_wait_foreground(pgid, launched, p->text, 0);
        long elapsed = (long)(time(NULL) - start);
        if (elapsed >= 1)
            prompt_set_last_duration(elapsed);
    }
}
