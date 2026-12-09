/*
 * builtins.c - el commands elly el shell bynfzha bnfs-ho mn 8er fork/exec
 *
 * el commands zy cd w exit lazm t8yr f state el shell nfso (el directory aw
 * el process), f mynf3sh ttzbt f child process. kol wa7da btrg3 el status
 * 3shan $?.
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "shell.h"

typedef int (*BuiltinFunction)(SimpleCommand *cmd);

typedef struct {
    const char     *name;
    BuiltinFunction function;
    const char     *usage;
} Builtin;

static int builtin_cd(SimpleCommand *cmd);
static int builtin_pwd(SimpleCommand *cmd);
static int builtin_exit(SimpleCommand *cmd);
static int builtin_help(SimpleCommand *cmd);

static const Builtin builtins[] = {
    { "cd",   builtin_cd,   "cd [directory]  change the working directory" },
    { "pwd",  builtin_pwd,  "pwd             print the working directory" },
    { "exit", builtin_exit, "exit [status]   leave the shell" },
    { "help", builtin_help, "help            list the built-in commands" }
};

#define BUILTIN_COUNT ((int)(sizeof builtins / sizeof builtins[0]))

/* btdwr 3la esm el command fl table, lw msh builtin btrg3 -1 */
int builtin_lookup(const char *name)
{
    int i;

    if (name == NULL)
        return -1;
    for (i = 0; i < BUILTIN_COUNT; i++) {
        if (strcmp(builtins[i].name, name) == 0)
            return i;
    }
    return -1;
}

int builtin_run(SimpleCommand *cmd)
{
    int index = builtin_lookup(cmd->argv[0]);

    if (index < 0)
        return 1;
    return builtins[index].function(cmd);
}

/* cd [dir] - lw mafesh argument byro7 3la $HOME */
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

/* pwd - bytb3 el path el 7aly */
static int builtin_pwd(SimpleCommand *cmd)
{
    char buffer[PATH_MAX];

    if (cmd->argc > 1) {
        fprintf(stderr, "%s: pwd: too many arguments\n", SHELL_NAME);
        return 1;
    }
    if (getcwd(buffer, sizeof buffer) == NULL) {
        fprintf(stderr, "%s: pwd: %s\n", SHELL_NAME, strerror(errno));
        return 1;
    }
    printf("%s\n", buffer);
    return 0;
}

/* exit [status] - by2fl el shell bl status el m3taha aw a5r status */
static int builtin_exit(SimpleCommand *cmd)
{
    int status = shell_last_status;

    if (cmd->argc > 2) {
        fprintf(stderr, "%s: exit: too many arguments\n", SHELL_NAME);
        return 1;
    }
    if (cmd->argc == 2) {
        char *end = NULL;
        long value = strtol(cmd->argv[1], &end, 10);

        if (cmd->argv[1][0] == '\0' || end == NULL || *end != '\0') {
            fprintf(stderr, "%s: exit: %s: numeric argument required\n",
                    SHELL_NAME, cmd->argv[1]);
            shell_exit(2);
        }
        status = (int)(value & 0xFF);
    }
    shell_exit(status);
    return status;
}

/* help - bytb3 el builtin commands el mawgoda */
static int builtin_help(SimpleCommand *cmd)
{
    int i;

    (void)cmd;
    printf("%s built-in commands:\n", SHELL_NAME);
    for (i = 0; i < BUILTIN_COUNT; i++)
        printf("  %s\n", builtins[i].usage);
    return 0;
}
