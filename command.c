/*
 * command.c - functions bt3ml create w free ll structs bta3t el commands
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

/* bt3ml struct gded l command wa7d */
SimpleCommand *cmd_create(void)
{
    SimpleCommand *cmd = calloc(1, sizeof(SimpleCommand));
    if (cmd == NULL) {
        perror("calloc");
        exit(1);
    }
    return cmd;
}

/* btzwd argument 3la el command */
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

/* btsgl esm el input file (<) */
void cmd_set_input(SimpleCommand *cmd, const char *path)
{
    if (cmd == NULL || path == NULL)
        return;
    free(cmd->in_file);
    cmd->in_file = strdup(path);
}

/* btsgl esm el output file (> aw >>) */
void cmd_set_output(SimpleCommand *cmd, const char *path, int append)
{
    if (cmd == NULL || path == NULL)
        return;
    free(cmd->out_file);
    cmd->out_file = strdup(path);
    cmd->append = append;
}

/* btfdy el memory bta3t command wa7d */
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

/* bt3ml pipeline gded w t7ot feh awl command */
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

/* btzwd el command el tany b3d el pipe */
void pipeline_set_second(Pipeline *pl, SimpleCommand *second)
{
    if (pl == NULL || second == NULL)
        return;
    pl->cmds[1] = second;
    pl->ncmds = 2;
}

/* btfdy el memory bta3t el pipeline kolo */
void pipeline_free(Pipeline *pl)
{
    int i;
    if (pl == NULL)
        return;
    for (i = 0; i < pl->ncmds; i++)
        cmd_free(pl->cmds[i]);
    free(pl);
}
