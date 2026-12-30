# Implementation notes

This document describes the mini-shell's implementation and technical trade-offs.

## Command processing

The main loop prints the prompt, reads up to 255 characters via `fgets()`, removes the trailing newline with `strcspn()`, and tokenizes the input by spaces using `strtok()`. The resulting `args` array ends with a null pointer, as required by `execvp()`.

A pipeline takes precedence over other command modes. Otherwise the shell handles its built-ins first, then delegates external commands to a child process.

## Process lifecycle

`fork()` creates a child process. The child calls `execvp()`, which searches the executable using PATH and replaces the child's program image. The parent calls `wait(NULL)` for foreground commands. The built-ins `cd`, `help`, and `exit` run in the parent, because changing a child's current directory would not change the shell's directory.

## Redirection

For the first `<` or `>` token in an external command, the child opens the specified file and uses `dup2()` to redirect its standard input (descriptor 0) or output (descriptor 1). It closes the original descriptor and cuts the argument list before the operator.

Output redirection uses `O_WRONLY | O_CREAT | O_TRUNC` and mode `0644` (subject to the process umask). Input redirection uses `O_RDONLY`.

## Pipeline

```text
                 kernel pipe
command 1          write ---> read          command 2
(stdout)  ------> fd[1]        fd[0] ------> (stdin)
```

The parent creates the pipe before the two forks, so both children inherit the same endpoints. The first redirects stdout to the write end; the second redirects stdin to the read end. Each child closes the redundant descriptors, the parent closes both endpoints, and the parent waits twice.

Closing the unused write descriptors is important: a reader sees EOF only after all open write ends have been closed.

## Background command

The final `&` token is removed before execution. The parent skips the blocking wait and prints the PID. This is basic asynchronous execution, not full POSIX job control.

## Known limitations

The original project uses fixed-size buffers and has no complete syntax validation, token-count guard, quoting or shell expansion. It handles one pipe or the first redirection rather than arbitrary command compositions. It also does not reliably reap completed background children, and uses generic `wait()` rather than waiting for a specific foreground PID. System call failures in the pipeline path are not comprehensively handled. These are natural areas for future hardening, not features of the original implementation.
