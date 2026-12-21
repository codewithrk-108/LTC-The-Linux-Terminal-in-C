/*
 * input.h - reads one line from the user.
 *
 * On a terminal the line is read in raw mode so we can handle TAB
 * (autocomplete), backspace, Ctrl+C and Ctrl+D ourselves. When stdin is
 * not a terminal (e.g. `echo ls | ./ltc`) a plain line read is used.
 */
#ifndef LTC_INPUT_H
#define LTC_INPUT_H

#include <stddef.h>

/* Returns 1 when a line was read into `buf`, 0 on end of input (Ctrl+D). */
int input_read_line(char *buf, size_t size);

#endif
