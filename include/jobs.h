/*
 * jobs.h - the background job table and foreground waiting.
 *
 * Every job runs in its own process group (pgid), so signals such as
 * Ctrl+C / Ctrl+Z reach the whole pipeline and never the shell.
 * Job numbers are 1-based positions in the table.
 */
#ifndef LTC_JOBS_H
#define LTC_JOBS_H

#include <sys/types.h>
#include "config.h"

typedef struct {
    int number;            /* 1-based job number (filled by get/snapshot)  */
    pid_t pgid;            /* process group of the job                     */
    int alive;             /* processes of the job not yet reaped          */
    int stopped;           /* 1 if stopped (Ctrl+Z, SIGSTOP, SIGTTIN, ...) */
    int last_status;       /* wait status of the last process that ended   */
    char name[SHELL_MAX_LINE];
} Job;

/* Adds a job; returns its number, or -1 if the table is full. */
int jobs_add(pid_t pgid, int nprocs, const char *name, int stopped);

/* Copies job `number` into `out`. Returns 1 if it exists. */
int jobs_get(int number, Job *out);

/* Like jobs_get, but also removes the job from the table. */
int jobs_take(int number, Job *out);

void jobs_mark_running(int number);

/* Copies every job into `out`; returns how many were copied. */
int jobs_snapshot(Job *out, int max);

/* SIGCHLD handler: reaps finished background jobs and reports them. */
void jobs_on_sigchld(int sig);

/*
 * Gives the terminal to process group `pgid` and waits for its `nprocs`
 * processes. With `resume` set, SIGCONT is sent first (used by `fg`).
 * If the job is stopped (Ctrl+Z) it is moved into the job table.
 */
void jobs_wait_foreground(pid_t pgid, int nprocs, const char *name, int resume);

#endif
