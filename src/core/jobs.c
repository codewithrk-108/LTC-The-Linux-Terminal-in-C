/*
 * jobs.c - the background job table, SIGCHLD reaping, and foreground waits.
 *
 * The table is touched both by normal code and by the SIGCHLD handler, so
 * every public function blocks SIGCHLD while it reads or edits the table.
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "jobs.h"

static Job table[SHELL_MAX_JOBS];
static int job_count;

/* ---- helpers ---------------------------------------------------------- */

static void block_sigchld(sigset_t *old)
{
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGCHLD);
    sigprocmask(SIG_BLOCK, &set, old);
}

static void restore_mask(const sigset_t *old)
{
    sigprocmask(SIG_SETMASK, old, NULL);
}

static void remove_at(int index)
{
    memmove(&table[index], &table[index + 1], (job_count - index - 1) * sizeof table[0]);
    job_count--;
}

static int valid_number(int number)
{
    return number >= 1 && number <= job_count;
}

/* ---- table operations ------------------------------------------------- */

int jobs_add(pid_t pgid, int nprocs, const char *name, int stopped)
{
    sigset_t old;
    block_sigchld(&old);

    int number = -1;
    if (job_count < SHELL_MAX_JOBS) {
        Job *job = &table[job_count++];
        memset(job, 0, sizeof *job);
        job->pgid = pgid;
        job->alive = nprocs;
        job->stopped = stopped;
        snprintf(job->name, sizeof job->name, "%s", name);
        number = job_count;
    }

    restore_mask(&old);
    return number;
}

int jobs_get(int number, Job *out)
{
    sigset_t old;
    block_sigchld(&old);
    int found = valid_number(number);
    if (found) {
        *out = table[number - 1];
        out->number = number;
    }
    restore_mask(&old);
    return found;
}

int jobs_take(int number, Job *out)
{
    sigset_t old;
    block_sigchld(&old);
    int found = valid_number(number);
    if (found) {
        *out = table[number - 1];
        out->number = number;
        remove_at(number - 1);
    }
    restore_mask(&old);
    return found;
}

void jobs_mark_running(int number)
{
    sigset_t old;
    block_sigchld(&old);
    if (valid_number(number))
        table[number - 1].stopped = 0;
    restore_mask(&old);
}

int jobs_snapshot(Job *out, int max)
{
    sigset_t old;
    block_sigchld(&old);
    int n = job_count < max ? job_count : max;
    for (int i = 0; i < n; i++) {
        out[i] = table[i];
        out[i].number = i + 1;
    }
    restore_mask(&old);
    return n;
}

/* ---- SIGCHLD ---------------------------------------------------------- */

static void report_finished(const Job *job)
{
    int ok = WIFEXITED(job->last_status) && WEXITSTATUS(job->last_status) == 0;
    char msg[SHELL_MAX_LINE + 64];
    int n = snprintf(msg, sizeof msg, "\n%s with pid %d exited %s\n",
                     job->name, (int)job->pgid, ok ? "normally" : "abnormally");
    if (n > (int)sizeof msg - 1)
        n = sizeof msg - 1;
    ssize_t written = write(STDOUT_FILENO, msg, n); /* async-signal-safe */
    (void)written;
}

void jobs_on_sigchld(int sig)
{
    (void)sig;
    int saved_errno = errno;

    int i = 0;
    while (i < job_count) {
        Job *job = &table[i];
        int status;
        pid_t r;
        while ((r = waitpid(-job->pgid, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
            if (WIFSTOPPED(status)) {
                job->stopped = 1;
            } else if (WIFCONTINUED(status)) {
                job->stopped = 0;
            } else { /* exited or killed */
                job->alive--;
                job->last_status = status;
            }
        }
        int gone = job->alive <= 0 || (r < 0 && errno == ECHILD);
        if (gone) {
            report_finished(job);
            remove_at(i);
        } else {
            i++;
        }
    }

    errno = saved_errno;
}

/* ---- foreground ------------------------------------------------------- */

void jobs_wait_foreground(pid_t pgid, int nprocs, const char *name, int resume)
{
    int tty = isatty(STDIN_FILENO);
    if (tty)
        tcsetpgrp(STDIN_FILENO, pgid); /* job now receives Ctrl+C / Ctrl+Z */
    if (resume)
        kill(-pgid, SIGCONT);

    int stopped = 0, interrupted = 0;
    while (nprocs > 0) {
        int status;
        pid_t r = waitpid(-pgid, &status, WUNTRACED);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (WIFSTOPPED(status)) {
            stopped = 1;
            break;
        }
        if (WIFSIGNALED(status) && WTERMSIG(status) == SIGINT)
            interrupted = 1;
        nprocs--;
    }

    if (tty)
        tcsetpgrp(STDIN_FILENO, getpgrp()); /* take the terminal back */

    if (interrupted)
        putchar('\n'); /* keep the next prompt off the "^C" line */
    if (stopped) {
        int number = jobs_add(pgid, nprocs, name, 1);
        printf("\n[%d] Stopped %s\n", number, name);
    }
}
