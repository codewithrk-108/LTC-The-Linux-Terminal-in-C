/*
 * input.c - a tiny line editor.
 *
 * The terminal is put in "raw" mode (no line buffering, no echo) while a
 * line is typed, so that we see every key as it is pressed:
 *
 *   printable  -> appended and echoed
 *   Backspace  -> deletes the last character
 *   TAB        -> autocomplete (see autocomplete.c)
 *   Enter      -> finishes the line
 *   Ctrl+D     -> end of input when the line is empty (exits the shell)
 *   Ctrl+C     -> discards the line and shows a fresh prompt
 *   arrows     -> ignored
 */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "autocomplete.h"
#include "input.h"
#include "prompt.h"
#include "signals.h"

#define KEY_CTRL_D    4
#define KEY_BACKSPACE 127
#define KEY_ESCAPE    27

static struct termios saved_termios;
static int raw_enabled;

static void raw_mode_disable(void)
{
    if (raw_enabled) {
        tcsetattr(STDIN_FILENO, TCSADRAIN, &saved_termios);
        raw_enabled = 0;
    }
}

static void raw_mode_enable(void)
{
    static int registered;
    if (tcgetattr(STDIN_FILENO, &saved_termios) == -1)
        return;
    if (!registered) {
        atexit(raw_mode_disable); /* never leave the terminal broken */
        registered = 1;
    }
    struct termios raw = saved_termios;
    raw.c_lflag &= ~(ICANON | ECHO); /* byte-at-a-time, we echo ourselves */
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSADRAIN, &raw) == 0)
        raw_enabled = 1;
}

/* Used when stdin is a file or a pipe instead of a terminal. */
static int read_line_plain(char *buf, size_t size)
{
    if (!fgets(buf, (int)size, stdin))
        return 0;
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

static void handle_tab(char *buf, size_t size, size_t *len)
{
    int listed = 0;
    size_t old_len = *len;
    size_t added = autocomplete_line(buf, size, &listed);
    *len = strlen(buf);

    if (listed) { /* candidates were printed: redraw prompt and line */
        prompt_print();
        fputs(buf, stdout);
    } else if (added) {
        fputs(buf + old_len, stdout);
    }
}

int input_read_line(char *buf, size_t size)
{
    if (!isatty(STDIN_FILENO))
        return read_line_plain(buf, size);

    size_t len = 0;
    buf[0] = '\0';
    signals_take_interrupt();
    raw_mode_enable();

    for (;;) {
        char c;
        ssize_t r = read(STDIN_FILENO, &c, 1);

        if (r < 0 && errno == EINTR) {
            if (signals_take_interrupt()) { /* Ctrl+C: start over */
                len = 0;
                buf[0] = '\0';
                putchar('\n');
                prompt_print();
            }
            continue;
        }
        if (r <= 0) { /* read error or EOF */
            raw_mode_disable();
            return 0;
        }

        if (c == '\n' || c == '\r') {
            putchar('\n');
            break;
        } else if (c == KEY_BACKSPACE || c == '\b') {
            if (len > 0) {
                buf[--len] = '\0';
                fputs("\b \b", stdout);
            }
        } else if (c == '\t') {
            handle_tab(buf, size, &len);
        } else if (c == KEY_CTRL_D) {
            if (len == 0) {
                raw_mode_disable();
                return 0;
            }
        } else if (c == KEY_ESCAPE) {
            char seq[2]; /* arrow keys send ESC [ X: swallow them */
            if (read(STDIN_FILENO, seq, sizeof seq) < 0)
                continue;
        } else if (!iscntrl((unsigned char)c) && len + 1 < size) {
            buf[len++] = c;
            buf[len] = '\0';
            putchar(c);
        }
        fflush(stdout);
    }

    raw_mode_disable();
    return 1;
}
