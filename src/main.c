/*
 * LTC - The Linux Terminal in C
 * Author : Rohan Kumar (IIIT Hyderabad)
 *
 * main.c - the read / parse / execute loop.
 *
 *     prompt_print()            ui/prompt.c
 *     input_read_line()         ui/input.c       (+ ui/autocomplete.c)
 *     history_add()             core/history.c
 *     split_segments()          core/parser.c    "a ; b & c"
 *     parse_pipeline()          core/parser.c    "x < in | y > out"
 *     execute_pipeline()        core/executor.c  (+ core/jobs.c, builtins/)
 */
#include <stdio.h>

#include "config.h"
#include "executor.h"
#include "history.h"
#include "input.h"
#include "parser.h"
#include "paths.h"
#include "prompt.h"
#include "signals.h"
#include "utils.h"

static void run_line(const char *line)
{
    static Segment segments[SHELL_MAX_SEGMENTS];
    static Pipeline pipeline;

    int count = split_segments(line, segments, SHELL_MAX_SEGMENTS);
    for (int i = 0; i < count; i++) {
        if (parse_pipeline(segments[i].text, &pipeline) == 0)
            execute_pipeline(&pipeline, segments[i].background);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0); /* children must not inherit buffered output */

    paths_init();
    history_load();
    signals_install_shell();

    char line[SHELL_MAX_LINE];
    for (;;) {
        prompt_print();
        if (!input_read_line(line, sizeof line)) { /* Ctrl+D */
            putchar('\n');
            break;
        }
        if (str_is_blank(line))
            continue;

        history_add(line);
        history_save();
        run_line(line);
    }
    return 0;
}
