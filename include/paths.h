/*
 * paths.h - the shell's "home" directory and '~' handling.
 *
 * Like the original assignment, "home" is the directory the shell was
 * started from, and '~' refers to it.
 */
#ifndef LTC_PATHS_H
#define LTC_PATHS_H

#include <stddef.h>

/* Records the current directory as the shell's home. Call once at start. */
void paths_init(void);

const char *paths_home(void);

/* "~" or "~/x" -> "<home>" or "<home>/x"; other paths are copied as-is. */
void paths_expand(const char *in, char *out, size_t size);

/* "<home>/x" -> "~/x"; other paths are copied as-is. */
void paths_shorten(const char *in, char *out, size_t size);

/* out = dir + "/" + name, without doubling a trailing '/'. */
void path_join(char *out, size_t size, const char *dir, const char *name);

#endif
