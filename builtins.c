/*
 * builtins.c - el commands elly btsht8l gwa el shell process nfso (cd, pwd, exit)
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "shell.h"

/* btt2kd lw el command builtin wla la */
int is_builtin(const char *name)
{
    if (name == NULL)
        return 0;
    return strcmp(name, "cd") == 0 ||
           strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0;
}

/* cd [dir] - lw mfesh dir byro7 3la $HOME */
static int builtin_cd(SimpleCommand *cmd)
{
    const char *target;

    if (cmd->argc > 2) {
        fprintf(stderr, "%s: cd: too many arguments\n", SHELL_NAME);
        return 1;
    }

    target = (cmd->argc == 1) ? getenv("HOME") : cmd->argv[1];
    if (target == NULL || *target == '\0') {
        fprintf(stderr, "%s: cd: HOME not set\n", SHELL_NAME);
        return 1;
    }

    if (chdir(target) != 0) {
        fprintf(stderr, "%s: cd: %s: %s\n", SHELL_NAME, target, strerror(errno));
        return 1;
    }
    return 0;
}

/* pwd - bytb3 el current working directory */
static int builtin_pwd(SimpleCommand *cmd)
{
    char buf[PATH_MAX];

    if (cmd->argc > 1) {
        fprintf(stderr, "%s: pwd: too many arguments\n", SHELL_NAME);
        return 1;
    }
    if (getcwd(buf, sizeof(buf)) == NULL) {
        fprintf(stderr, "%s: pwd: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    printf("%s\n", buf);
    return 0;
}

/* exit [status] - by2fl el shell w yfdy el memory */
static int builtin_exit(SimpleCommand *cmd)
{
    int status = last_status;

    if (cmd->argc > 2) {
        fprintf(stderr, "%s: exit: too many arguments\n", SHELL_NAME);
        return 1;
    }
    if (cmd->argc == 2) {
        char *end = NULL;
        long val = strtol(cmd->argv[1], &end, 10);

        if (cmd->argv[1][0] == '\0' || end == NULL || *end != '\0') {
            fprintf(stderr, "%s: exit: %s: numeric argument required\n",
                    SHELL_NAME, cmd->argv[1]);
            shell_exit(2);
        }
        status = (int)(val & 0xFF);
    }
    shell_exit(status);
    return status;
}

int run_builtin(SimpleCommand *cmd)
{
    if (strcmp(cmd->argv[0], "cd") == 0)
        return builtin_cd(cmd);
    if (strcmp(cmd->argv[0], "pwd") == 0)
        return builtin_pwd(cmd);
    if (strcmp(cmd->argv[0], "exit") == 0)
        return builtin_exit(cmd);
    return 1;
}
