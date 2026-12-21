/*
 * utils.h - small string and directory helpers used across the shell.
 */
#ifndef LTC_UTILS_H
#define LTC_UTILS_H

/* 1 if the string is empty or contains only whitespace. */
int str_is_blank(const char *s);

/* Strips leading/trailing whitespace in place; returns the new start. */
char *str_trim(char *s);

/* qsort comparator for an array of `char *`, case-insensitive. */
int str_ci_compare(const void *a, const void *b);

/*
 * Reads the entries of `path` into a newly allocated, case-insensitively
 * sorted array of strings. Entries starting with '.' are skipped unless
 * `include_hidden` is set. Returns the count, or -1 if the directory
 * cannot be opened. Release the result with dir_list_free().
 */
int dir_list_sorted(const char *path, int include_hidden, char ***out);
void dir_list_free(char **names, int count);

#endif
