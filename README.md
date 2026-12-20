# CSE233 Assignment 3 - Mini Shell

**Name:** Moaz Ammar  
**Student ID:** 24100453  

This is an implementation of a simple Bash-like shell in C using Flex and Bison for parsing, and POSIX system calls (`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`) for process creation and command execution.

---

## How to Build and Run

Make sure `gcc`, `make`, `flex`, and `bison` are installed.

To build the executable:
```bash
make
```

To run the shell:
```bash
./minishell
```

To clean compiled files:
```bash
make clean
```

---

## File Structure

- `shell.l`: Lex/Flex scanner file that tokenizes commands, arguments, pipes, redirections, background operator, assignments, and ignores comments (`#`) and whitespace.
- `shell.y`: Yacc/Bison parser file that defines grammar rules and builds `SimpleCommand` and `Pipeline` data structures without executing them in the parser actions.
- `shell.h`: Common header file with struct definitions and function prototypes.
- `command.c`: Functions to create, update, and free `SimpleCommand` and `Pipeline` structs.
- `parser.c`: Interface between the main shell loop and Flex/Bison.
- `executor.c`: Handles running commands using `fork()`, `execvp()`, setting up I/O redirection (`dup2`), single pipes (`pipe`), and waiting for children with `waitpid()`.
- `builtins.c`: Built-in commands (`cd`, `pwd`, `exit`) executed directly inside the shell process.
- `main.c`: Main shell loop, displays the `minishell> ` prompt, reads lines with `getline()`, handles `Ctrl-D` (EOF), and updates environment variables.
- `Makefile`: Automates building the project with `flex` and `bison -d`.
- `screenshots/`: Contains screenshots demonstrating the shell execution and test cases.

---

## Implemented Features

1. **Shell Loop & Prompt**:
   - Displays `minishell> ` prompt repeatedly.
   - Ignores empty lines and lines containing only whitespace.
   - Ignores comments starting with `#`.
   - Handles `Ctrl-D` (EOF) by exiting cleanly.
   - Ignores `SIGINT` (Ctrl-C) at the prompt so the shell doesn't terminate unexpectedly, and resets signals to default in child processes.

2. **Command Execution**:
   - Executes external programs using `fork()` and `execvp()`.
   - Supports command-line arguments (e.g., `ls -l /tmp`).
   - Uses system `PATH` to locate binaries when no `/` is given.
   - Handles errors gracefully (e.g. prints `command not found` or error message if permission is denied) without terminating the shell.

3. **Built-in Commands**:
   - `cd [dir]`: Changes current directory. If no directory is passed, changes to `HOME`. Handles invalid directories with an informative error message.
   - `pwd`: Prints the current working directory.
   - `exit [status]`: Terminates the minishell cleanly with the specified exit status (or the last command status).

4. **Environment Variables**:
   - Inherits environment from parent process.
   - Expands `$VAR` references in command lines to their environment values (or empty string if undefined).
   - Supports `$?` to get the exit code of the last command.
   - Supports simple variable assignment `NAME=value`.

5. **I/O Redirection**:
   - Input redirection: `cmd < file` (redirects stdin).
   - Output redirection: `cmd > file` (creates or truncates file, redirects stdout).
   - Append redirection: `cmd >> file` (creates or appends to file).
   - Properly closes file descriptors in both parent and children to prevent fd leaks.
   - Supports redirection on built-in commands by saving and restoring stdin/stdout.

6. **Pipelines**:
   - Supports a single pipeline: `cmd1 | cmd2`.
   - Connects stdout of `cmd1` to stdin of `cmd2` using `pipe()` and `dup2()`.
   - Parent waits for both child processes before returning to the prompt.

7. **Background Execution**:
   - Commands ending with `&` run in the background.
   - Shell reaps finished background processes using `waitpid(..., WNOHANG)`.

8. **Error Handling**:
   - Syntax errors caught by Bison call `yyerror()` and recover using `error EOL` so the shell never crashes on malformed input.

---

## Known Limitations

- Only a single pipe (`cmd1 | cmd2`) is supported as requested in the assignment specifications; chaining 2 or more pipes is treated as a syntax error.
- Quoting (single or double quotes) and backslash escaping are not implemented.
- No complex job control (`jobs`, `fg`, `bg`) beyond background `&` execution.
