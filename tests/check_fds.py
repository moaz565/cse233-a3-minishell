#!/usr/bin/env python3
"""Check that the shell does not leak file descriptors.

The shell is started with pipes for stdin/stdout/stderr, then it is given a
long series of commands that each open and close a redirection (">", ">>",
"<", and both ends of a pipe).  The number of entries in /proc/<pid>/fd is
compared before and after: a shell that forgets to close a descriptor grows
with every command.

Usage:  python3 tests/check_fds.py [path/to/minishell]
"""

import os
import subprocess
import sys
import time

SHELL = sys.argv[1] if len(sys.argv) > 1 else "./minishell"
WORK = "/tmp/ms_fd_check.txt"
ROUNDS = 200


def fd_count(pid):
    try:
        return len(os.listdir("/proc/%d/fd" % pid))
    except FileNotFoundError:
        return -1


def main():
    if not os.path.exists(SHELL):
        print("error: %s not found - run 'make' first" % SHELL)
        return 2

    proc = subprocess.Popen(
        [SHELL],
        stdin=subprocess.PIPE,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        text=True,
    )

    def send(text):
        proc.stdin.write(text)
        proc.stdin.flush()

    # Warm up so that the one-off descriptors of the first command are gone.
    send("echo warm-up > %s\n" % WORK)
    send("cat < %s > /dev/null\n" % WORK)
    send("echo warm | cat > /dev/null\n")
    time.sleep(0.3)
    before = fd_count(proc.pid)

    for i in range(ROUNDS):
        send("echo line%d > %s\n" % (i, WORK))
        send("cat < %s > /dev/null\n" % WORK)
        send("echo appended >> %s\n" % WORK)
        send("echo pipe%d | cat > /dev/null\n" % i)
    time.sleep(1.0)
    after = fd_count(proc.pid)

    send("exit 0\n")
    proc.stdin.close()
    proc.wait(timeout=10)

    commands = ROUNDS * 4
    print("commands run:            %d" % commands)
    print("open descriptors before: %d" % before)
    print("open descriptors after:  %d" % after)
    if before < 0 or after < 0:
        print("FAIL: could not read /proc/<pid>/fd")
        return 1
    if after <= before:
        print("PASS: no descriptor leak")
        return 0
    print("FAIL: %d descriptor(s) leaked" % (after - before))
    return 1


if __name__ == "__main__":
    sys.exit(main())
