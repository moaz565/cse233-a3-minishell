#!/usr/bin/env python3
"""Record a real terminal session of the mini shell.

The shell is started on a pseudo-terminal, so the transcript is exactly what a
user sees: the prompt, the typed command echoed by the terminal, the command
output and the error messages.  Ctrl-D (0x04) is sent at the end to show the
shell leaving on end of file.

Usage:  python3 tests/pty_session.py [path/to/minishell] [output.log]
"""

import os
import pty
import select
import subprocess
import sys
import time

SHELL = sys.argv[1] if len(sys.argv) > 1 else "./minishell"
OUTPUT = sys.argv[2] if len(sys.argv) > 2 else "tests/logs/pty_session.log"

COMMANDS = [
    "pwd",
    "echo hello from the mini shell",
    "echo $HOME",
    "GREETING=hi",
    "echo $GREETING there",
    "cd /tmp",
    "pwd",
    "cd /nope/nope",
    "pwd",
    "echo first line > /tmp/ms_pty.txt",
    "cat < /tmp/ms_pty.txt",
    "echo second line >> /tmp/ms_pty.txt",
    "cat < /tmp/ms_pty.txt",
    "ls /usr/bin | wc -l",
    "pwd | cat",
    "nosuchcommand_xyz",
    "/etc/passwd",
    "echo a | | b",
    "cat < /tmp/ms_missing_pty.txt",
    "# a comment line",
    "echo $?",
    "help",
    "cd /",
    "pwd",
    "exit 0",
]


def drain(master, timeout):
    """Read whatever the terminal has produced until it goes quiet."""
    data = b""
    deadline = time.time() + timeout
    while time.time() < deadline:
        ready, _, _ = select.select([master], [], [], 0.05)
        if not ready:
            continue
        try:
            chunk = os.read(master, 4096)
        except OSError:
            break
        if not chunk:
            break
        data += chunk
        deadline = time.time() + timeout
    return data


def main():
    if not os.path.exists(SHELL):
        print("error: %s not found - run 'make' first" % SHELL)
        return 2

    master, slave = pty.openpty()
    child = subprocess.Popen(
        [SHELL],
        stdin=slave,
        stdout=slave,
        stderr=slave,
        close_fds=True,
        start_new_session=True,
    )
    os.close(slave)

    transcript = b""
    transcript += drain(master, 0.4)
    for command in COMMANDS:
        os.write(master, (command + "\n").encode())
        transcript += drain(master, 0.4)

    os.write(master, b"\x04")          # Ctrl-D
    transcript += drain(master, 0.6)
    child.wait(timeout=10)
    os.close(master)

    text = transcript.decode("utf-8", "replace").replace("\r\n", "\n")
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with open(OUTPUT, "w", encoding="utf-8") as handle:
        handle.write(text)
    print("wrote %s (%d bytes), shell exit status %d" % (OUTPUT, len(text), child.returncode))
    return 0


if __name__ == "__main__":
    sys.exit(main())
