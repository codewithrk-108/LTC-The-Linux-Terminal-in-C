/*
 * parser.c - splits input into segments, pipelines and commands.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"
#include "utils.h"

int split_segments(const char *line, Segment *out, int max)
{
    char buf[SHELL_MAX_LINE];
    size_t len = 0;
    int count = 0;

    for (const char *p = line;; p++) {
        char c = *p;
        if (c == ';' || c == '&' || c == '\0') {
            buf[len] = '\0';
            char *text = str_trim(buf);
            if (*text && count < max) {
                snprintf(out[count].text, sizeof out[count].text, "%s", text);
                out[count].background = (c == '&');
                count++;
            }
            len = 0;
            if (c == '\0')
                break;
        } else if (len + 1 < sizeof buf) {
            buf[len++] = c;
        }
    }
    return count;
}

static int syntax_error(const char *message)
{
    fprintf(stderr, "ltc: syntax error: %s\n", message);
    return -1;
}

/* What the next word on the line will be used for. */
typedef enum { WORD_ARG, WORD_INPUT, WORD_OUTPUT, WORD_APPEND } WordRole;

int parse_pipeline(const char *text, Pipeline *p)
{
    memset(p, 0, sizeof *p);
    snprintf(p->text, sizeof p->text, "%s", text);

    char *store = p->storage;
    char *store_end = p->storage + sizeof p->storage;
    Command *cmd = &p->cmds[0];
    p->count = 1;
    WordRole role = WORD_ARG;

    const char *s = text;
    while (*s) {
        if (isspace((unsigned char)*s)) {
            s++;
            continue;
        }

        if (*s == '|') {
            if (role != WORD_ARG)
                return syntax_error("missing file name before '|'");
            if (cmd->argc == 0)
                return syntax_error("empty command before '|'");
            if (p->count == SHELL_MAX_PIPELINE)
                return syntax_error("too many commands in pipeline");
            cmd = &p->cmds[p->count++];
            s++;
            continue;
        }

        if (*s == '<' || *s == '>') {
            if (role != WORD_ARG)
                return syntax_error("missing file name after redirection");
            if (*s == '<') {
                role = WORD_INPUT;
                s += 1;
            } else if (s[1] == '>') {
                role = WORD_APPEND;
                s += 2;
            } else {
                role = WORD_OUTPUT;
                s += 1;
            }
            continue;
        }

        /* A plain word: copy it into storage. */
        char *word = store;
        while (*s && !isspace((unsigned char)*s) && !strchr("|<>", *s)) {
            if (store >= store_end - 1)
                return syntax_error("line too long");
            *store++ = *s++;
        }
        *store++ = '\0';

        switch (role) {
        case WORD_ARG:
            if (cmd->argc >= SHELL_MAX_ARGS - 1)
                return syntax_error("too many arguments");
            cmd->argv[cmd->argc++] = word; /* argv stays NULL-terminated */
            break;
        case WORD_INPUT:
            cmd->input_file = word;
            break;
        case WORD_OUTPUT:
        case WORD_APPEND:
            cmd->output_file = word;
            cmd->append = (role == WORD_APPEND);
            break;
        }
        role = WORD_ARG;
    }

    if (role != WORD_ARG)
        return syntax_error("missing file name after redirection");
    if (cmd->argc == 0)
        return syntax_error("empty command");
    return 0;
}
