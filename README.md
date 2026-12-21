# LTC : The Linux Terminal in C

A small interactive shell written in C: builtins, programs in the foreground
and background, pipes, I/O redirection, job control, signals, history and
TAB completion.

<img src="docs/images/terminal.jpeg"></img>

## Build and run

```bash
make        # builds ./ltc
./ltc       # or: make run
```

Linux is the target (`pinfo` reads `/proc`). Everything else also builds and
runs on macOS.

## Code layout

```
include/            one header per module, each describing its API
src/
  main.c            the read -> parse -> execute loop
  ui/
    prompt.c        "user@host:~/dir took 3s$ "
    input.c         raw-mode line editor (backspace, TAB, Ctrl+C, Ctrl+D)
    autocomplete.c  TAB completion of file / directory names
  core/
    parser.c        "a ; b & c"  and  "cmd < in | cmd2 >> out"  -> structs
    executor.c      fork/exec, pipes, redirection, running builtins
    jobs.c          background job table, SIGCHLD reaping, fg waiting
    signals.c       what the shell catches / ignores / resets for children
    history.c       last 20 commands in <home>/history.txt
  builtins/
    builtins.c      name -> function table (+ `help`)
    basic.c         pwd, echo, history, exit
    cd.c            cd
    ls.c            ls
    discover.c      discover
    pinfo.c         pinfo
    job_control.c   jobs, sig, fg, bg
  util/
    paths.c         home directory and '~' expansion
    utils.c         string helpers and sorted directory listing
```

How a line flows through the shell:

1. `input_read_line()` reads keys until Enter (TAB calls `autocomplete_line()`).
2. `split_segments()` cuts the line at `;` (foreground) and `&` (background).
3. `parse_pipeline()` turns each segment into `Command`s with `argv` and redirections.
4. `execute_pipeline()` runs a lone builtin in the shell itself, and forks
   everything else into its own process group, wired together with pipes.
5. Foreground jobs get the terminal until they finish or are stopped (Ctrl+Z);
   background jobs go into the job table and are reported when they exit.

Adding a builtin: write `int builtin_x(int argc, char **argv)` in
`src/builtins/`, declare it in `include/builtins.h`, and add a row to the table
in `src/builtins/builtins.c`.

## Features

### Builtins

| Command | Usage |
|---|---|
| `cd` | `cd`, `cd ~`, `cd ~/dir`, `cd ..`, `cd .`, `cd -`, `cd dir`, `cd /abs/path` |
| `pwd` | prints the current directory |
| `echo` | prints its arguments; runs of spaces/tabs collapse to one space |
| `ls` | `ls [-a] [-l] [paths...]`; `-la`/`-al` and any order of flags and paths |
| `discover` | `discover [dir] [-d] [-f] ["name"]` – recursive search, like `find` |
| `pinfo` | `pinfo [pid]` – pid, state, virtual memory, executable path |
| `history` | the last 10 commands (20 are kept in `history.txt`) |
| `jobs` | `jobs [-r] [-s]` – background jobs, running and/or stopped |
| `sig` | `sig <job> <signal-number>` – send a signal to a job |
| `fg` | `fg <job>` – bring a job to the foreground |
| `bg` | `bg <job>` – resume a stopped job in the background |
| `help`, `exit` | list builtins / quit |

`~` means the directory the shell was started from.

### Programs, foreground and background

<img src="docs/images/fg.jpeg"></img>
<img src="docs/images/bg.jpeg"></img>

Any other command is run with `execvp`. Ending a command with `&` runs it in
the background; when it finishes the shell prints
`<name> with pid <pid> exited normally|abnormally`. A foreground command that
takes 1 second or more shows `took Ns` in the next prompt.

<img src="docs/images/pinfo.jpeg"></img>

### I/O redirection and pipes

<img src="docs/images/io.jpeg"></img>
<img src="docs/images/pipe.jpeg"></img>

`<`, `>` and `>>` work on any command of a pipeline, and any number of commands
can be joined with `|`. Builtins work inside pipelines too (`ls -l | wc -l`).

### History

<img src="docs/images/history.jpeg"></img>

### Signals

* **Ctrl+C** – interrupts the foreground job; at the prompt it clears the line.
* **Ctrl+Z** – stops the foreground job and moves it to the job list.
* **Ctrl+D** – exits the shell (on an empty line).

### Autocomplete

<img src="docs/images/auto.jpeg"></img>

Pressing TAB completes the last word as a file or directory name. With one
match the name is completed (with a trailing `/` for directories); with several
matches they are listed and the common prefix is filled in.
