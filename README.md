# CSE233 Assignment 3 - Mini Shell

**Name:** Moaz Ammar  
**Student ID:** 24100453  

This project is a small Unix shell written in C using Flex and Bison for parsing, and POSIX system calls (`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`) for running commands.

## How to Build and Run

You need `gcc`, `make`, `flex`, and `bison` installed.

Build:
```bash
make
```

Run:
```bash
./minishell
```

Clean build files:
```bash
make clean
```

## Files

- `shell.l`: Flex scanner. Splits input into tokens (`WORD`, `PIPE`, `LT`, `GT`, `GTGT`, `AMP`, `ASSIGN`, `EOL`), skips whitespace and `#` comments, and expands `$VAR` and `$?`.
- `shell.y`: Bison parser. Defines grammar rules and builds `SimpleCommand` and `Pipeline` structs without running commands inside parser actions.
- `shell.h`: Shared structs and function declarations.
- `command.c`: Functions to create and free `SimpleCommand` and `Pipeline`.
- `parser.c`: Connects `main.c` with Flex and Bison.
- `executor.c`: Runs built-in commands, forks external commands, sets up redirection (`dup2`) and single pipes (`pipe`), and waits for child processes.
- `builtins.c`: Built-in commands (`cd`, `pwd`, `exit`) that run inside the shell process.
- `main.c`: Main loop with `minishell> ` prompt, `getline()`, `Ctrl-D` exit, and variable assignment.
- `Makefile`: Compiles everything into `./minishell` using `flex` and `bison -d`.
- `screenshots/`: Screenshots of the shell running in a Linux terminal.

## Features

- **Shell Loop and Prompt**: Shows `minishell> `, ignores empty/whitespace lines and `#` comments, exits cleanly on `Ctrl-D`, and ignores `SIGINT` at the prompt.
- **Command Execution**: Uses `fork()` and `execvp()` with arguments and `PATH` lookup. Prints an error message if a command is not found or cannot run, and returns to the prompt.
- **Built-in Commands**: `cd [dir]` (goes to `HOME` if no dir is given), `pwd`, and `exit [status]`.
- **Environment Variables**: Inherits parent environment, expands `$VAR` (empty if not set) and `$?`, and supports `NAME=value` assignment lines. Arguments containing `=` (like `ls --color=auto` or `echo a=b`) work normally.
- **I/O Redirection**: Supports `<`, `>`, and `>>` with `open()` and `dup2()`, and closes all extra file descriptors. Also works for built-ins by saving and restoring stdin/stdout.
- **Single Pipeline**: Supports `cmd1 | cmd2` using `pipe()` and `dup2()`, waiting for both children before showing the prompt again.
- **Background Execution**: Supports `&` at the end of a command and cleans up finished children with `waitpid(..., WNOHANG)`.
- **Error Handling**: Uses `yyerror()` and Bison `error EOL` recovery so bad input does not crash the shell.

## Known Limitations

- Only one pipe (`cmd1 | cmd2`) is supported per line.
- No quotes (`"..."` / `'...'`) or backslash escaping.
- No job control (`jobs`, `fg`, `bg`) beyond `&`.
- `NAME=value` is only for assignment lines, not as a prefix before a command.
