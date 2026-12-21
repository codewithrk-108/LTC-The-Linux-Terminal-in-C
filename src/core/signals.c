/*
 * signals.c - which signals the shell catches, ignores, or passes on.
 */
#include <signal.h>
#include <string.h>

#include "jobs.h"
#include "signals.h"

static volatile sig_atomic_t interrupted;

static void on_sigint(int sig)
{
    (void)sig;
    interrupted = 1;
}

static void set_handler(int sig, void (*handler)(int), int flags)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = flags;
    sigaction(sig, &sa, NULL);
}

void signals_install_shell(void)
{
    /* No SA_RESTART: Ctrl+C must interrupt read() at the prompt. */
    set_handler(SIGINT, on_sigint, 0);
    set_handler(SIGCHLD, jobs_on_sigchld, SA_RESTART);

    /* The shell itself never stops; terminal control calls must not block. */
    set_handler(SIGQUIT, SIG_IGN, 0);
    set_handler(SIGTSTP, SIG_IGN, 0);
    set_handler(SIGTTIN, SIG_IGN, 0);
    set_handler(SIGTTOU, SIG_IGN, 0);
}

void signals_reset_for_child(void)
{
    int sigs[] = {SIGINT, SIGQUIT, SIGTSTP, SIGTTIN, SIGTTOU, SIGCHLD};
    for (size_t i = 0; i < sizeof sigs / sizeof sigs[0]; i++)
        set_handler(sigs[i], SIG_DFL, 0);

    sigset_t none;
    sigemptyset(&none);
    sigprocmask(SIG_SETMASK, &none, NULL);
}

int signals_take_interrupt(void)
{
    int was = interrupted;
    interrupted = 0;
    return was;
}
