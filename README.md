# Mini-Shell in C

![C](https://img.shields.io/badge/Language-C-00599C?logo=c&logoColor=white)
![Unix](https://img.shields.io/badge/Target-Unix%20%2F%20Linux-222?logo=linux&logoColor=white)
![POSIX](https://img.shields.io/badge/API-POSIX-555)

A minimal Unix command interpreter built from scratch in C to understand how shells manage processes, arguments, file descriptors and inter-process communication.

Developed by **[Abderrahmen Aissaoui](https://github.com/abderrahmenaissaoui)** and **Ali Manoubi**.

## What it does

| Feature | Example | Implementation |
| --- | --- | --- |
| External commands | `ls -la`, `pwd`, `date` | `fork()`, `execvp()`, `wait()` |
| Built-in commands | `cd /tmp`, `help`, `exit` | Executed in the shell process |
| Output redirection | `echo hello > output.txt` | `open()`, `dup2()` |
| Input redirection | `cat < output.txt` | `open()`, `dup2()` |
| Single pipeline | `ls \| grep txt` | `pipe()`, two child processes |
| Background execution | `sleep 5 &` | No blocking wait; child PID displayed |

The implementation uses the C standard library and POSIX system calls, with no third-party dependencies.

## Build and run

Use a Linux environment with GCC or another POSIX-compatible C compiler and Make (e.g. Linux, WSL with a Linux distribution, or a VM).

```bash
git clone https://github.com/abderrahmenaissaoui/mini-shell-c.git
cd mini-shell-c
make
./minishell
```

Alternatively, compile directly:

```bash
cc -std=c11 -Wall -Wextra -pedantic src/main.c -o minishell
./minishell
```

## Example session

```text
minishell>echo Hello from minishell
Hello from minishell
minishell>echo Hello > demo.txt
minishell>cat < demo.txt
Hello
minishell>cat demo.txt | grep Hello
Hello
minishell>exit
Goodbye!
```

Operators must be separated with spaces, as shown. This is an illustrative interactive session.

## How it works

```mermaid
flowchart TD
    A["Read command with fgets()"] --> B["Split into argv with strtok()"]
    B --> C{"Contains | ?"}
    C -- Yes --> D["pipe() + fork() twice"]
    D --> E["Connect stdout to stdin with dup2()"]
    E --> F["Close unused descriptors; wait()"]
    C -- No --> G{"Built-in?"}
    G -- Yes --> H{"Which built-in?"}
    H -- "cd / help" --> L["Run in parent"]
    H -- exit --> M["Terminate shell"]
    G -- No --> I["fork()"]
    I --> J["Child: apply redirection; execvp()"]
    I --> K["Parent: wait() or continue in background"]
    F --> A
    L --> A
    K --> A
```

- **Process management:** the shell remains the parent while a child runs an external command.
- **File descriptors:** redirection modifies a child's standard input or output before execution.
- **Inter-process communication:** a pipeline connects two children through a kernel-managed pipe.
- **Built-ins:** `cd` must change the working directory of the shell itself, not a child.

Read [the technical notes](docs/architecture.md) for the implementation details and trade-offs.

## Project structure

```text
mini-shell-c/
├── src/main.c             # Original project implementation
├── docs/architecture.md   # Technical explanation
├── tests/smoke.sh         # Regression checks for supported examples
├── .github/workflows/     # Automated Linux build and test
├── Makefile
├── .gitignore
└── README.md
```

Run the smoke tests with:

```bash
make test
```

## Scope and limitations

This is an educational shell, not a replacement for Bash. It intentionally preserves the original implementation:

- Space-delimited tokens only; no quoted arguments, environment-variable expansion, or glob expansion.
- One pipe between two external commands, or one input/output redirection; no general operator chaining.
- Basic background execution without job control or complete child-process reaping.
- Fixed 256-byte input buffer and 50-entry argument array; the original parser does not safely reject excessive argument counts.
- Built-ins do not participate in pipelines or redirection.

The repository adds documentation, build tooling and smoke tests without rewriting the original source.
