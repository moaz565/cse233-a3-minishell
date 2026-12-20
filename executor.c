/*
 * executor.c - bynfz el command aw el pipeline elly et3mlo parse
 *
 * - lw builtin (cd, pwd, exit): bysht8l gwa el shell nfso
 * - ay command tany: by3ml fork() w execvp() fl child
 * - lw pipe (cmd1 | cmd2): by3ml pipe() w 2 children w dup2()
 */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shell.h"

int last_status = 0;

/* byft7 el redirection files (<, >, >>) w ywgh stdin/stdout fl child */
static int setup_redirections(const SimpleCommand *cmd)
{
    int fd;

    if (cmd->in_file != NULL) {
        fd = open(cmd->in_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->in_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (cmd->out_file != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        fd = open(cmd->out_file, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->out_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }

    return 0;
}

/* bystna el child y5ls w bysgl el exit status bta3o */
static int wait_child(pid_t pid)
{
    int status;
    int code = 1;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        perror("waitpid");
        last_status = 1;
        return 1;
    }

    if (WIFEXITED(status))
        code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status))
        code = 128 + WTERMSIG(status);

    last_status = code;
    return code;
}

/* bysh8l command gwa el child process (builtin aw external b execvp) */
static void exec_in_child(SimpleCommand *cmd)
{
    if (is_builtin(cmd->argv[0])) {
        int code = run_builtin(cmd);
        fflush(NULL);
        _exit(code);
    }

    execvp(cmd->argv[0], cmd->argv);
    /* lw wslna hna yb2a execvp fshlt */
    if (errno == ENOENT) {
        fprintf(stderr, "%s: %s: command not found\n", SHELL_NAME, cmd->argv[0]);
        _exit(127);
    }
    fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->argv[0], strerror(errno));
    _exit(126);
}

/* bynfz command wa7d (builtin fl shell, aw fork/exec fl child) */
static int run_single(SimpleCommand *cmd, int background)
{
    pid_t pid;

    /* el builtins elly mfhash pipe btsht8l gwa el shell process nfso */
    if (is_builtin(cmd->argv[0]) && !background) {
        int saved_in = -1;
        int saved_out = -1;
        int code;

        /* lw fe redirection m3 builtin, bn7fz stdin/stdout w nrg3hom b3d ma y5ls */
        if (cmd->in_file != NULL)
            saved_in = dup(STDIN_FILENO);
        if (cmd->out_file != NULL)
            saved_out = dup(STDOUT_FILENO);

        fflush(NULL);
        if (setup_redirections(cmd) < 0) {
            code = 1;
        } else {
            code = run_builtin(cmd);
            fflush(NULL);
        }

        if (saved_in >= 0) {
            dup2(saved_in, STDIN_FILENO);
            close(saved_in);
        }
        if (saved_out >= 0) {
            dup2(saved_out, STDOUT_FILENO);
            close(saved_out);
        }
        last_status = code;
        return code;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        last_status = 1;
        return 1;
    }

    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        if (setup_redirections(cmd) < 0)
            _exit(1);
        exec_in_child(cmd);
    }

    if (background) {
        fprintf(stderr, "[%ld]\n", (long)pid);
        last_status = 0;
        return 0;
    }

    return wait_child(pid);
}

/* bynfz pipe ben 2 commands: cmd1 | cmd2 */
static int run_pipe(SimpleCommand *left, SimpleCommand *right, int background)
{
    int fds[2];
    pid_t pid1;
    pid_t pid2;

    if (pipe(fds) < 0) {
        perror("pipe");
        last_status = 1;
        return 1;
    }

    /* awl child (cmd1): byktb fl pipe */
    pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        close(fds[0]);
        close(fds[1]);
        last_status = 1;
        return 1;
    }
    if (pid1 == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        close(fds[0]);
        if (dup2(fds[1], STDOUT_FILENO) < 0) {
            perror("dup2");
            _exit(1);
        }
        close(fds[1]);
        if (setup_redirections(left) < 0)
            _exit(1);
        exec_in_child(left);
    }

    /* tany child (cmd2): by2ra mn el pipe */
    pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        close(fds[0]);
        close(fds[1]);
        wait_child(pid1);
        last_status = 1;
        return 1;
    }
    if (pid2 == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        close(fds[1]);
        if (dup2(fds[0], STDIN_FILENO) < 0) {
            perror("dup2");
            _exit(1);
        }
        close(fds[0]);
        if (setup_redirections(right) < 0)
            _exit(1);
        exec_in_child(right);
    }

    /* el parent by2fl el 2 ends bto3 el pipe 3shan may7slsh hang aw fd leak */
    close(fds[0]);
    close(fds[1]);

    if (background) {
        fprintf(stderr, "[%ld] [%ld]\n", (long)pid1, (long)pid2);
        last_status = 0;
        return 0;
    }

    wait_child(pid1);
    return wait_child(pid2);
}

int execute_pipeline(Pipeline *pl)
{
    if (pl == NULL || pl->ncmds == 0) {
        last_status = 0;
        return 0;
    }
    if (pl->ncmds == 1)
        return run_single(pl->cmds[0], pl->background);
    return run_pipe(pl->cmds[0], pl->cmds[1], pl->background);
}
