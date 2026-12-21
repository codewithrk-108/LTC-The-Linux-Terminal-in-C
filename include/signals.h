/*
 * signals.h - signal setup for the shell and for the children it starts.
 *
 *   Ctrl+C  at the prompt clears the line; while a job runs it only hits the job.
 *   Ctrl+Z  is ignored by the shell; a foreground job stops and becomes a job.
 *   Ctrl+D  (end of input) exits the shell - handled in input.c.
 */
#ifndef LTC_SIGNALS_H
#define LTC_SIGNALS_H

void signals_install_shell(void);

/* Restores default signal handling; called in a child before exec. */
void signals_reset_for_child(void);

/* Returns 1 (and clears the flag) if Ctrl+C was pressed at the prompt. */
int signals_take_interrupt(void);

#endif
