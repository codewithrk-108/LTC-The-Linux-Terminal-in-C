/*
 * history.h - remembers the last HISTORY_CAPACITY input lines on disk.
 */
#ifndef LTC_HISTORY_H
#define LTC_HISTORY_H

void history_load(void);               /* read <home>/history.txt          */
void history_add(const char *line);    /* skips blanks and repeats         */
void history_save(void);               /* write <home>/history.txt         */
void history_print(int count);         /* print the most recent `count`    */

#endif
