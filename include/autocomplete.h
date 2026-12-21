/*
 * autocomplete.h - TAB completion of file and directory names.
 */
#ifndef LTC_AUTOCOMPLETE_H
#define LTC_AUTOCOMPLETE_H

#include <stddef.h>

/*
 * Completes the last word of `line` (capacity `size`) in place.
 *
 * - One match: the full name is appended, followed by '/' for a directory
 *   or ' ' for a file.
 * - Several matches: they are printed one per line, `*listed` is set to 1
 *   (the caller must redraw the prompt), and their common prefix is appended.
 *
 * Returns the number of characters appended to `line`.
 */
size_t autocomplete_line(char *line, size_t size, int *listed);

#endif
