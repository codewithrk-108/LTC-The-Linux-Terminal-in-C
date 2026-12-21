/*
 * parser.h - turns an input line into commands the executor can run.
 *
 * Parsing happens in two steps:
 *
 *   1. split_segments(): "a ; b & c"  ->  [a (fg), b (bg), c (fg)]
 *   2. parse_pipeline(): "cat < in | sort > out"
 *                        ->  [ {cat, in=<in>}, {sort, out=<out>} ]
 */
#ifndef LTC_PARSER_H
#define LTC_PARSER_H

#include "config.h"

/* One piece of the input line, ended by ';', '&' or end of line. */
typedef struct {
    char text[SHELL_MAX_LINE];
    int background; /* 1 if the segment ended with '&' */
} Segment;

/* One command of a pipeline, with its own redirections. */
typedef struct {
    char *argv[SHELL_MAX_ARGS]; /* NULL-terminated, like execvp wants */
    int argc;
    char *input_file;  /* "< file"            (NULL if none) */
    char *output_file; /* "> file" or ">> file" (NULL if none) */
    int append;        /* 1 for ">>"                          */
} Command;

/* Commands connected with '|'. A single command is a pipeline of one. */
typedef struct {
    Command cmds[SHELL_MAX_PIPELINE];
    int count;
    char text[SHELL_MAX_LINE];        /* original text, used as job name */
    char storage[SHELL_MAX_LINE * 2]; /* backing memory for argv words   */
} Pipeline;

/* Splits `line` on ';' and '&'. Returns the number of segments written. */
int split_segments(const char *line, Segment *out, int max);

/* Parses one segment. Returns 0 on success, -1 on a syntax error. */
int parse_pipeline(const char *text, Pipeline *out);

#endif
