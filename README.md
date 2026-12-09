# CSE233 - Assignment 3: Mini Shell

Simple Bash-like shell in C using Flex, Bison, and POSIX system calls (`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`/`close`).

Author: Moaz Ammar

## Build & Run

Make sure `gcc`/`cc`, `make`, `flex`, and `bison` are installed:

```sh
make
./minishell
```

To clean build files:

```sh
make clean
```

If `flex` or `bison` are in a custom path:

```sh
make FLEX=/path/to/flex BISON=/path/to/bison
```

## Project Structure

- `shell.l`: Flex scanner (tokens: `WORD`, `PIPE`, `LT`, `GT`, `GTGT`, `AMP`, `ASSIGN`, `ASSIGN_EMPTY`, `EOL`, comments `#`, and `$VAR` / `$?` expansion).
- `shell.y`: Bison grammar that builds `SimpleCommand` and `Pipeline` structs and handles syntax errors with `yyerror`.
- `shell.h`: Shared structs and function prototypes.
- `command.c`: Memory arena and builder functions for `SimpleCommand` and `Pipeline`.
- `parser.c`: Calls `yy_scan_string` and `yyparse` for each line and returns the `ParsedLine` to `main.c`.
- `executor.c`: Runs built-ins, forks external commands, sets up redirections (`dup2`) and single pipes (`pipe`), and waits for children.
- `builtins.c`: Built-in commands (`cd`, `pwd`, `exit`, `help`) running directly in the shell process.
- `main.c`: Main prompt loop (`minishell> `), `getline`, `Ctrl-D` (EOF) handling, and variable assignments.
- `Makefile`: Builds `minishell` using `flex` and `bison -d`.
- `theory/theory-answers.pdf`: Written answers for the OS concepts used in this assignment.
- `tests/`: Automated test script (`run_tests.sh`), FD leak check (`check_fds.py`), and logs.
- `screenshots/`: Screenshots of test runs.

## Implemented Features

- **Shell Loop & Prompt**: Prints `minishell> `, reads commands line by line, ignores empty/whitespace-only lines and `#` comments, and exits cleanly on `Ctrl-D` (EOF). Ignores `SIGINT`/`SIGQUIT` in the shell itself and restores default handlers in child processes.
- **Command Execution**: Forks a child and calls `execvp` with arguments and `PATH` lookup. Prints clear error messages (`command not found` / `permission denied`) without crashing the shell.
- **Built-in Commands**: `cd [dir]` (defaults to `$HOME`), `pwd`, `exit [status]`, and `help`, executed inside the shell process.
- **Environment Variables**: Inherits parent environment, expands `$VAR` (empty string if undefined) and `$?` (last exit status), and supports `NAME=value` assignment.
- **I/O Redirection**: Supports `< file`, `> file` (truncate/create), and `>> file` (append/create) using `open` and `dup2`, closing all extra file descriptors. Built-ins also support redirection by saving and restoring `stdin`/`stdout`.
- **Single Pipeline**: Supports `cmd1 | cmd2` using `pipe` and `dup2`, waiting for both children before returning to the prompt.
- **Error Handling**: Syntax errors are caught by `yyerror` with Bison error recovery so the shell continues running.

## Extra Features

- Per-command environment overrides (`FOO=bar env`, `PATH=/bin ls`).
- Background execution with `&` (reaps finished background children with `waitpid(..., WNOHANG)`).
- `$?` last exit status expansion and `#` comments.
- `help` built-in command.

## Known Limitations

- Only a single pipe (`cmd1 | cmd2`) is supported; `a | b | c` gives a syntax error.
- No quoting (`"..."` / `'...'`), escaping, globbing (`*`), or command substitution.
- Redirections must come after a command word (`> file` alone is a syntax error).
- `#` starts a comment anywhere in a word.
- No job control (`jobs`, `fg`, `bg`) beyond `&` background execution.

## Testing

```sh
make
./tests/run_tests.sh
python3 tests/check_fds.py
```
