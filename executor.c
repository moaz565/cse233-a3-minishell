/*
 * executor.c - bynfz el command line elly et3mlo parse
 *
 * - lw builtin command: bysht8l gwa el shell nfso (w by7fz stdin/stdout w yrg3hom lw fe redirection)
 * - ay command tany: by3ml fork() w execvp() fl child
 * - lw pipeline (cmd1 | cmd2): by3ml pipe() w 2 children w yrbt hom b dup2()
 * - el parent by2fl kol el fds elly ft7ha w bystna el children w ysgl el status l $?
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shell.h"

int shell_last_status = 0;

void shell_set_status(int status)
{
    shell_last_status = status;
}

/* byft7 el redirection files (<, >, >>) w ywgh stdin/stdout lehom */
static int apply_redirections(const SimpleCommand *cmd)
{
    if (cmd->in_path != NULL) {
        int fd = open(cmd->in_path, O_RDONLY);

        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->in_path, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            fprintf(stderr, "%s: dup2: %s\n", SHELL_NAME, strerror(errno));
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (cmd->out_path != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->out_path, flags, 0666);

        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->out_path, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            fprintf(stderr, "%s: dup2: %s\n", SHELL_NAME, strerror(errno));
            close(fd);
            return -1;
        }
        close(fd);
    }

    return 0;
}

/*
 * bysh8l builtin gwa el shell nfso: lw fe redirection by7fz stdin/stdout
 * fl awl w b3d ma y5ls byrg3hom tany w y2fl el copies 3shan may7slsh fd leak.
 */
static int run_builtin_in_shell(SimpleCommand *cmd)
{
    int saved_in = -1;
    int saved_out = -1;
    int status;

    fflush(NULL);

    if (cmd->in_path != NULL) {
        int fd = open(cmd->in_path, O_RDONLY);

        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->in_path, strerror(errno));
            return 1;
        }
        saved_in = dup(STDIN_FILENO);
        if (saved_in < 0 || dup2(fd, STDIN_FILENO) < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->in_path, strerror(errno));
            if (saved_in >= 0)
                close(saved_in);
            close(fd);
            return 1;
        }
        close(fd);
    }

    if (cmd->out_path != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->out_path, flags, 0666);

        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->out_path, strerror(errno));
            if (saved_in >= 0) {
                dup2(saved_in, STDIN_FILENO);
                close(saved_in);
            }
            return 1;
        }
        saved_out = dup(STDOUT_FILENO);
        if (saved_out < 0 || dup2(fd, STDOUT_FILENO) < 0) {
            fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, cmd->out_path, strerror(errno));
            if (saved_out >= 0)
                close(saved_out);
            close(fd);
            if (saved_in >= 0) {
                dup2(saved_in, STDIN_FILENO);
                close(saved_in);
            }
            return 1;
        }
        close(fd);
    }

    status = builtin_run(cmd);

    fflush(NULL);
    if (saved_in >= 0) {
        dup2(saved_in, STDIN_FILENO);
        close(saved_in);
    }
    if (saved_out >= 0) {
        dup2(saved_out, STDOUT_FILENO);
        close(saved_out);
    }
    return status;
}

/* bystna el child y5ls w by7wl el wait status l exit code 3shan $? */
static int wait_for_child(pid_t pid)
{
    int status;
    int code;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        fprintf(stderr, "%s: waitpid: %s\n", SHELL_NAME, strerror(errno));
        shell_set_status(1);
        return 1;
    }

    if (WIFEXITED(status))
        code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status))
        code = 128 + WTERMSIG(status);
    else
        code = 1;

    shell_set_status(code);
    return code;
}

/*
 * lw execvp() fshlt: bndwr 3la el file fl PATH 3shan nfr2 ben
 * "command not found" (127) w "permission denied" (126).
 */
static void report_exec_failure(const char *name, int error)
{
    char candidate[PATH_MAX];

    if (strchr(name, '/') != NULL) {
        if (access(name, F_OK) != 0) {
            fprintf(stderr, "%s: %s: no such file or directory\n", SHELL_NAME, name);
            _exit(127);
        }
        if (access(name, X_OK) != 0) {
            fprintf(stderr, "%s: %s: permission denied\n", SHELL_NAME, name);
            _exit(126);
        }
        fprintf(stderr, "%s: %s: %s\n", SHELL_NAME, name, strerror(error));
        _exit(126);
    }

    {
        const char *path = getenv("PATH");
        const char *start = path;
        int seen = 0;

        while (start != NULL && *start != '\0') {
            const char *end = strchr(start, ':');
            size_t length = (end != NULL) ? (size_t)(end - start) : strlen(start);
            int fits = (length == 0) || (length + 1 + strlen(name) < sizeof candidate);

            if (fits) {
                if (length == 0) {
                    snprintf(candidate, sizeof candidate, "%s", name);
                } else {
                    memcpy(candidate, start, length);
                    candidate[length] = '/';
                    strcpy(candidate + length + 1, name);
                }
                if (access(candidate, F_OK) == 0) {
                    seen = 1;
                    if (access(candidate, X_OK) == 0)
                        break;
                }
            }
            if (end == NULL)
                break;
            start = end + 1;
        }
        if (seen) {
            fprintf(stderr, "%s: %s: permission denied\n", SHELL_NAME, name);
            _exit(126);
        }
    }
    fprintf(stderr, "%s: %s: command not found\n", SHELL_NAME, name);
    _exit(127);
}

/* gwa el child process: bnzbt el env prefixes w nsh8l el command */
static void run_in_child(SimpleCommand *cmd)
{
    int error;
    int i;

    /* NAME=value elly abl el command btt7t fl child da bs */
    for (i = 0; i < cmd->nenv; i++) {
        if (setenv(cmd->env_name[i], cmd->env_value[i], 1) != 0) {
            fprintf(stderr, "%s: %s: cannot set variable: %s\n",
                    SHELL_NAME, cmd->env_name[i], strerror(errno));
            _exit(1);
        }
    }

    if (builtin_lookup(cmd->argv[0]) >= 0) {
        int status = builtin_run(cmd);

        fflush(NULL);
        _exit(status);
    }

    execvp(cmd->argv[0], cmd->argv);
    error = errno;
    report_exec_failure(cmd->argv[0], error);
}

/* by3ml fork w yzbt el redirection w ysh8l command wa7d */
static int execute_single(SimpleCommand *cmd, int background)
{
    pid_t pid;
    int status;

    if (builtin_lookup(cmd->argv[0]) >= 0 && !background) {
        status = run_builtin_in_shell(cmd);
        shell_set_status(status);
        return status;
    }

    pid = fork();
    if (pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", SHELL_NAME, strerror(errno));
        shell_set_status(1);
        return 1;
    }
    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        if (apply_redirections(cmd) < 0)
            _exit(1);
        run_in_child(cmd);
        _exit(127);
    }

    if (background) {
        fprintf(stderr, "[%ld]\n", (long)pid);
        shell_set_status(0);
        return 0;
    }
    return wait_for_child(pid);
}

/* cmd1 | cmd2 : pipe wa7d w 2 children, el parent bystna el etnen */
static int execute_pipeline_of_two(SimpleCommand *left, SimpleCommand *right,
                                   int background)
{
    int fds[2];
    pid_t left_pid;
    pid_t right_pid;

    if (pipe(fds) < 0) {
        fprintf(stderr, "%s: pipe: %s\n", SHELL_NAME, strerror(errno));
        shell_set_status(1);
        return 1;
    }

    left_pid = fork();
    if (left_pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", SHELL_NAME, strerror(errno));
        close(fds[0]);
        close(fds[1]);
        shell_set_status(1);
        return 1;
    }
    if (left_pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        close(fds[0]);
        if (dup2(fds[1], STDOUT_FILENO) < 0) {
            fprintf(stderr, "%s: dup2: %s\n", SHELL_NAME, strerror(errno));
            _exit(1);
        }
        close(fds[1]);
        /* lw fe > file b3d el command hwa elly byksb 3n el pipe */
        if (apply_redirections(left) < 0)
            _exit(1);
        run_in_child(left);
        _exit(127);
    }

    right_pid = fork();
    if (right_pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", SHELL_NAME, strerror(errno));
        close(fds[0]);
        close(fds[1]);
        wait_for_child(left_pid);
        shell_set_status(1);
        return 1;
    }
    if (right_pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        close(fds[1]);
        if (dup2(fds[0], STDIN_FILENO) < 0) {
            fprintf(stderr, "%s: dup2: %s\n", SHELL_NAME, strerror(errno));
            _exit(1);
        }
        close(fds[0]);
        if (apply_redirections(right) < 0)
            _exit(1);
        run_in_child(right);
        _exit(127);
    }

    close(fds[0]);
    close(fds[1]);

    if (background) {
        fprintf(stderr, "[%ld] [%ld]\n", (long)left_pid, (long)right_pid);
        shell_set_status(0);
        return 0;
    }

    (void)wait_for_child(left_pid);
    return wait_for_child(right_pid);
}

int execute_pipeline(Pipeline *pl)
{
    if (pl == NULL || pl->ncmds == 0) {
        shell_set_status(0);
        return 0;
    }
    if (pl->ncmds == 1)
        return execute_single(pl->cmd[0], pl->background);
    return execute_pipeline_of_two(pl->cmd[0], pl->cmd[1], pl->background);
}
