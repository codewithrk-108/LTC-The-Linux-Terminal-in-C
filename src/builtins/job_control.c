/*
 * job_control.c - jobs, sig, fg, bg.
 *
 *   jobs [-r] [-s]   list background jobs (running / stopped only)
 *   sig <job> <n>    send signal number n to a job
 *   fg <job>         bring a job to the foreground and wait for it
 *   bg <job>         resume a stopped job in the background
 *
 * <job> is the number shown in [brackets] by `jobs`.
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "builtins.h"
#include "jobs.h"

static int parse_job_number(int argc, char **argv, int needed, const char *usage)
{
    if (argc < needed) {
        fprintf(stderr, "usage: %s\n", usage);
        return -1;
    }
    return atoi(argv[1]);
}

static int compare_by_name(const void *a, const void *b)
{
    return strcmp(((const Job *)a)->name, ((const Job *)b)->name);
}

int builtin_jobs(int argc, char **argv)
{
    int want_running = 0, want_stopped = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-r") == 0)
            want_running = 1;
        else if (strcmp(argv[i], "-s") == 0)
            want_stopped = 1;
        else {
            fprintf(stderr, "jobs: invalid flag '%s'\n", argv[i]);
            return 1;
        }
    }
    if (!want_running && !want_stopped)
        want_running = want_stopped = 1;

    static Job jobs[SHELL_MAX_JOBS];
    int count = jobs_snapshot(jobs, SHELL_MAX_JOBS);
    qsort(jobs, count, sizeof jobs[0], compare_by_name);

    for (int i = 0; i < count; i++) {
        const Job *job = &jobs[i];
        if (job->stopped ? want_stopped : want_running)
            printf("[%d] %s %s [%d]\n", job->number,
                   job->stopped ? "Stopped" : "Running", job->name, (int)job->pgid);
    }
    return 0;
}

int builtin_sig(int argc, char **argv)
{
    int number = parse_job_number(argc, argv, 3, "sig <job> <signal-number>");
    if (number < 0)
        return 1;

    Job job;
    if (!jobs_get(number, &job)) {
        fprintf(stderr, "sig: Job Not Found\n");
        return 1;
    }
    if (kill(-job.pgid, atoi(argv[2])) < 0) {
        perror("sig");
        return 1;
    }
    return 0;
}

int builtin_fg(int argc, char **argv)
{
    int number = parse_job_number(argc, argv, 2, "fg <job>");
    if (number < 0)
        return 1;

    Job job;
    if (!jobs_take(number, &job)) {
        fprintf(stderr, "fg: Job Not Found\n");
        return 1;
    }
    printf("%s\n", job.name);
    jobs_wait_foreground(job.pgid, job.alive, job.name, 1);
    return 0;
}

int builtin_bg(int argc, char **argv)
{
    int number = parse_job_number(argc, argv, 2, "bg <job>");
    if (number < 0)
        return 1;

    Job job;
    if (!jobs_get(number, &job)) {
        fprintf(stderr, "bg: Job Not Found\n");
        return 1;
    }
    kill(-job.pgid, SIGCONT);
    jobs_mark_running(number);
    return 0;
}
