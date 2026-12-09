#!/usr/bin/env bash
#
# CSE233 Assignment 3 - test driver for the mini shell.
#
# Each case pipes a small script into ./minishell and checks
#   1. the exit status the shell leaves with,
#   2. a pattern that must appear on stdout (command output),
#   3. a pattern that must appear on stderr (prompt / error messages).
#
# Every case leaves three files in tests/logs/:
#   NAME.in    the commands that were typed
#   NAME.log   the terminal transcript (prompt, output and errors, in order)
#   NAME.out / NAME.err   stdout and stderr kept apart for the checks
#
# Usage:  ./tests/run_tests.sh            (from the project directory)
#         SHELL_BIN=/path/to/minishell ./tests/run_tests.sh

set -u

SHELL_BIN=${SHELL_BIN:-./minishell}
LOG_DIR=${LOG_DIR:-tests/logs}

if [ ! -x "$SHELL_BIN" ]; then
    echo "error: $SHELL_BIN not found - run 'make' first" >&2
    exit 2
fi

mkdir -p "$LOG_DIR"

pass=0
fail=0
failed_cases=""

# run_case NAME EXPECTED_STATUS STDOUT_PATTERN STDERR_PATTERN < commands
run_case() {
    local name=$1 expected_status=$2 out_pattern=$3 err_pattern=$4
    local input="$LOG_DIR/$name.in"
    local log="$LOG_DIR/$name.log"
    local out="$LOG_DIR/$name.out"
    local err="$LOG_DIR/$name.err"
    local status ok why

    cat > "$input"

    # Transcript for a human reader: prompts, output and errors interleaved.
    "$SHELL_BIN" < "$input" > "$log" 2>&1
    status=$?

    # Second run with the streams apart, for the actual assertions.
    "$SHELL_BIN" < "$input" > "$out" 2> "$err"

    ok=1
    why=""
    if [ "$status" -ne "$expected_status" ]; then
        ok=0
        why="exit status $status, expected $expected_status"
    fi
    if [ -n "$out_pattern" ] && ! grep -Eq "$out_pattern" "$out"; then
        ok=0
        why="$why; stdout did not match /$out_pattern/"
    fi
    if [ -n "$err_pattern" ] && ! grep -Eq "$err_pattern" "$err"; then
        ok=0
        why="$why; stderr did not match /$err_pattern/"
    fi

    if [ "$ok" -eq 1 ]; then
        pass=$((pass + 1))
        printf 'PASS  %-28s (exit %d)\n' "$name" "$status"
    else
        fail=$((fail + 1))
        failed_cases="$failed_cases $name"
        printf 'FAIL  %-28s %s\n' "$name" "$why"
    fi
}

# ---------------------------------------------------------------- cases ----

# The prompt, plain command execution and end of file.
run_case 01_exec_basic 0 '^hello world$' 'minishell> ' <<'EOF'
echo hello world
echo one two three
EOF

# pwd prints an absolute path.
run_case 02_pwd 0 '^/.*$' '' <<'EOF'
pwd
EOF

# cd changes the working directory, and reports a bad argument.
run_case 03_cd 0 '^/tmp$' 'cd: /nope/nope: No such file or directory' <<'EOF'
cd /tmp
pwd
cd /nope/nope
pwd
EOF

# cd with no argument goes to $HOME.
run_case 04_cd_home 0 "^$HOME$" '' <<'EOF'
cd /tmp
cd
pwd
EOF

# cd with too many arguments is refused without changing directory.
run_case 05_cd_too_many 0 '^/tmp$' 'cd: too many arguments' <<'EOF'
cd /tmp
cd a b
pwd
EOF

# exit with a status leaves the shell with that status.
run_case 06_exit_status 7 '' '' <<'EOF'
echo leaving
exit 7
EOF

# exit with a non-numeric argument is refused.
run_case 07_exit_bad_status 2 '' 'exit: abc: numeric argument required' <<'EOF'
exit abc
EOF

# $VAR expansion, including an undefined variable (empty string).
run_case 08_env_expand 0 "^$HOME$" '' <<'EOF'
echo $HOME
echo [$NOT_SET_ANYWHERE]
EOF

# NAME=value updates the environment for later commands.
run_case 09_assignment 0 '^bar baz$' '' <<'EOF'
FOO=bar
echo $FOO baz
EOF

# > creates or truncates the file.
run_case 10_redirect_out 0 '^hi$' '' <<'EOF'
echo hi > /tmp/ms_redirect_out.txt
cat /tmp/ms_redirect_out.txt
EOF

# >> appends to the file.
run_case 11_redirect_append 0 '^two$' '' <<'EOF'
echo one > /tmp/ms_redirect_append.txt
echo two >> /tmp/ms_redirect_append.txt
cat /tmp/ms_redirect_append.txt
EOF

# < feeds the file to the command.
run_case 12_redirect_in 0 '^from-the-file$' '' <<'EOF'
echo from-the-file > /tmp/ms_redirect_in.txt
cat < /tmp/ms_redirect_in.txt
EOF

# Redirection of a built-in, and the shell's own stdout afterwards.
run_case 13_redirect_builtin 0 '^after$' '' <<'EOF'
pwd > /tmp/ms_redirect_pwd.txt
cat /tmp/ms_redirect_pwd.txt
echo after
EOF

# A single pipeline.
run_case 14_pipeline 0 '^[0-9]+$' '' <<'EOF'
ls /usr/bin | wc -l
EOF

# A pipeline whose left side is a built-in.
run_case 15_pipeline_builtin 0 '^/$' '' <<'EOF'
cd /
pwd | cat
EOF

# A three-command pipeline is beyond the supported grammar: reported, not fatal.
run_case 16_pipeline_limit 0 '^still-here$' 'syntax error' <<'EOF'
ls | wc -l | cat
echo still-here
EOF

# An unknown command, then the shell keeps going.
run_case 17_unknown_command 0 '^still-here$' 'nosuchcommand_xyz: command not found' <<'EOF'
nosuchcommand_xyz
echo still-here
EOF

# A file that cannot be executed.
run_case 18_not_executable 0 '^still-here$' 'permission denied' <<'EOF'
/etc/passwd
echo still-here
EOF

# A redirection target that cannot be opened.
run_case 19_bad_redirection 0 '^still-here$' '/tmp/does_not_exist_a3.txt: No such file or directory' <<'EOF'
cat < /tmp/does_not_exist_a3.txt
echo still-here
EOF

# Syntax errors are reported and the loop survives.
run_case 20_syntax_errors 0 '^still-here$' 'syntax error' <<'EOF'
| ls
echo a | | b
echo >
echo still-here
EOF

# Empty lines, whitespace-only lines and comments are ignored.
run_case 21_blank_and_comment 0 '^done$' '' <<'EOF'

   
# this whole line is a comment
echo done
EOF

# Background execution returns to the prompt immediately.
run_case 22_background 0 '^bg-done$' '\[[0-9]+\]' <<'EOF'
sleep 0.2 &
echo bg-done
EOF

# Commands with a slash are executed directly.
run_case 23_absolute_path 0 '^absolute$' '' <<'EOF'
/bin/echo absolute
EOF

# $? reports the status of the previous command.
run_case 24_last_status 0 '^1$' '' <<'EOF'
false
echo $?
EOF

# Arguments that look like options are passed through untouched.
run_case 25_args 0 '^hi$' '' <<'EOF'
echo -n hi
EOF

# An '=' inside an argument is part of the word, not an assignment.
run_case 26_equals_in_args 0 '^a=b$' '' <<'EOF'
echo a=b
EOF

# NAME=value with a '=' in the value, then the value is used.
run_case 27_assign_equals_value 0 '^k=v$' '' <<'EOF'
PAIR=k=v
echo $PAIR
EOF

# NAME=value in front of a command is an environment override for that command.
run_case 28_env_prefix 0 '^FOO=bar$' '' <<'EOF'
FOO=bar env | grep ^FOO=
EOF

# ...and only for that command: the shell itself does not keep it.
run_case 29_env_prefix_not_kept 0 '^\[\]$' '' <<'EOF'
FOO=bar env
echo [$FOO]
EOF

# Several prefixes, an empty value, redirection and a failing command together.
run_case 30_env_prefix_many 127 '^A=1$' '^minishell: nosuch: command not found$' <<'EOF'
A=1 B=2 E= env | grep -E ^[ABE]=
A=1 nosuch
EOF

# The overridden PATH is the one the command is looked up in.
run_case 31_env_prefix_path 127 '' 'ls: command not found' <<'EOF'
PATH=/nonexistent ls
EOF

# NAME=value with nothing before the pipe is still a syntax error.
run_case 32_assign_then_pipe_error 0 '^after$' 'syntax error' <<'EOF'
A=1 | cat
echo after
EOF

# ------------------------------------------------------------- summary ----

{
    echo "mini shell test run - $(date)"
    echo "binary: $SHELL_BIN"
    echo "passed: $pass"
    echo "failed: $fail"
    if [ "$fail" -ne 0 ]; then
        echo "failed cases:$failed_cases"
    fi
} | tee "$LOG_DIR/SUMMARY.txt"

[ "$fail" -eq 0 ]
