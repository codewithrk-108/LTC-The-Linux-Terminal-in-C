/*
 * prompt.h - prints the coloured "user@host:~/dir$ " prompt.
 */
#ifndef LTC_PROMPT_H
#define LTC_PROMPT_H

void prompt_print(void);

/* Shows "took Ns" in the next prompt (set after slow foreground commands). */
void prompt_set_last_duration(long seconds);

#endif
