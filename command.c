/*
 * command.c - functions to make and free command structs
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

/* make a new empty command struct */
SimpleCommand *cmd_create(void)
{
    SimpleCommand *cmd = calloc(1, sizeof(SimpleCommand));
    if (cmd == NULL) {
        perror("calloc");
        exit(1);
    }
    return cmd;
}

/* add one argument to the command */
void cmd_add_arg(SimpleCommand *cmd, const char *arg)
{
    if (cmd == NULL || arg == NULL)
        return;
    if (cmd->argc >= MAX_ARGS) {
        fprintf(stderr, "%s: too many arguments\n", SHELL_NAME);
        return;
    }
    cmd->argv[cmd->argc] = strdup(arg);
    if (cmd->argv[cmd->argc] == NULL) {
        perror("strdup");
        exit(1);
    }
    cmd->argc++;
    cmd->argv[cmd->argc] = NULL;
}

/* save input file name for < */
void cmd_set_input(SimpleCommand *cmd, const char *path)
{
    if (cmd == NULL || path == NULL)
        return;
    free(cmd->in_file);
    cmd->in_file = strdup(path);
}

/* save output file name for > or >> */
void cmd_set_output(SimpleCommand *cmd, const char *path, int append)
{
    if (cmd == NULL || path == NULL)
        return;
    free(cmd->out_file);
    cmd->out_file = strdup(path);
    cmd->append = append;
}

/* free all memory for one command */
void cmd_free(SimpleCommand *cmd)
{
    int i;
    if (cmd == NULL)
        return;
    for (i = 0; i < cmd->argc; i++)
        free(cmd->argv[i]);
    free(cmd->in_file);
    free(cmd->out_file);
    free(cmd);
}

/* make a new pipeline and put the first command in it */
Pipeline *pipeline_create(SimpleCommand *first)
{
    Pipeline *pl = calloc(1, sizeof(Pipeline));
    if (pl == NULL) {
        perror("calloc");
        exit(1);
    }
    if (first != NULL) {
        pl->cmds[0] = first;
        pl->ncmds = 1;
    }
    return pl;
}

/* add the second command after | */
void pipeline_set_second(Pipeline *pl, SimpleCommand *second)
{
    if (pl == NULL || second == NULL)
        return;
    pl->cmds[1] = second;
    pl->ncmds = 2;
}

/* free memory for the pipeline and its commands */
void pipeline_free(Pipeline *pl)
{
    int i;
    if (pl == NULL)
        return;
    for (i = 0; i < pl->ncmds; i++)
        cmd_free(pl->cmds[i]);
    free(pl);
}
