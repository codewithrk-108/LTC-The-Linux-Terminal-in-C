/*
 * config.h - compile-time limits and terminal colours shared by every module.
 */
#ifndef LTC_CONFIG_H
#define LTC_CONFIG_H

/* ---- size limits ------------------------------------------------------ */
#define SHELL_MAX_LINE      4096 /* longest input line                      */
#define SHELL_MAX_ARGS      256  /* arguments in one command                */
#define SHELL_MAX_PIPELINE  32   /* commands joined by '|'                  */
#define SHELL_MAX_SEGMENTS  64   /* commands separated by ';' or '&'        */
#define SHELL_MAX_JOBS      128  /* background jobs tracked at once         */
#define SHELL_PATH_MAX      4096 /* longest path we build                   */

/* ---- history ---------------------------------------------------------- */
#define HISTORY_FILE        "history.txt" /* stored in the shell's home dir */
#define HISTORY_CAPACITY    20            /* lines kept on disk             */
#define HISTORY_SHOWN       10            /* lines printed by `history`     */

/* ---- ANSI colours ----------------------------------------------------- */
#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_MAGENTA "\x1b[35m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_BOLD    "\x1b[1m"
#define COLOR_RESET   "\x1b[0m"

#endif
