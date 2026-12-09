/*
 * command.c - memory arena so8yra w functions bt3ml build ll structs bta3t el commands
 *
 * kol el strings w el structs elly btt7gz w e7na bn3ml parse l satr wa7d
 * btt7gz men el arena de, w b3d ma el satr y5ls (aw lw 7sl syntax error)
 * arena_reset() btfdy kol 7aga mra wa7da 3shan may7slsh memory leak.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

typedef struct ArenaNode {
    void *block;
    struct ArenaNode *next;
} ArenaNode;

static ArenaNode *arena_head = NULL;

void arena_init(void)
{
    arena_head = NULL;
}

/* bta7gz block memory w tsglha fl linked list 3shan nfdiha b3den */
void *arena_alloc(size_t size)
{
    void *block;
    ArenaNode *node;

    block = calloc(1, size);
    if (block == NULL) {
        fprintf(stderr, "%s: out of memory\n", SHELL_NAME);
        exit(1);
    }
    node = malloc(sizeof *node);
    if (node == NULL) {
        free(block);
        fprintf(stderr, "%s: out of memory\n", SHELL_NAME);
        exit(1);
    }
    node->block = block;
    node->next = arena_head;
    arena_head = node;
    return block;
}

/* bt3ml copy l string gwa el arena */
char *arena_strdup(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = arena_alloc(length);

    memcpy(copy, text, length);
    return copy;
}

/* btfdy kol el memory elly et7gzt fl arena */
void arena_reset(void)
{
    while (arena_head != NULL) {
        ArenaNode *node = arena_head;

        arena_head = node->next;
        free(node->block);
        free(node);
    }
}

/* bt3ml struct gded l command fady */
SimpleCommand *cmd_create(void)
{
    SimpleCommand *cmd = arena_alloc(sizeof *cmd);

    cmd->argc = 0;
    cmd->argv[0] = NULL;
    cmd->in_path = NULL;
    cmd->out_path = NULL;
    cmd->append = 0;
    return cmd;
}

/* btzwd argument 3la el command */
int cmd_add_arg(SimpleCommand *cmd, const char *arg)
{
    if (cmd->argc >= MAX_ARGS) {
        fprintf(stderr, "%s: too many arguments (limit %d)\n", SHELL_NAME, MAX_ARGS);
        return -1;
    }
    cmd->argv[cmd->argc] = arena_strdup(arg);
    cmd->argc++;
    cmd->argv[cmd->argc] = NULL;
    return 0;
}

/* btsgl esm el input file (<) */
int cmd_set_input(SimpleCommand *cmd, const char *path)
{
    cmd->in_path = arena_strdup(path);
    return 0;
}

/* btsgl esm el output file (> aw >>) */
int cmd_set_output(SimpleCommand *cmd, const char *path, int append)
{
    cmd->out_path = arena_strdup(path);
    cmd->append = append;
    return 0;
}

/* bt3ml pipeline gded w t7ot feh awl command */
Pipeline *pipeline_create(SimpleCommand *first)
{
    Pipeline *pl = arena_alloc(sizeof *pl);

    pl->ncmds = 0;
    pl->background = 0;
    pl->cmd[0] = NULL;
    pl->cmd[1] = NULL;
    if (first != NULL) {
        pl->cmd[0] = first;
        pl->ncmds = 1;
    }
    return pl;
}

/* btzwd el command el tany b3d el pipe */
int pipeline_append(Pipeline *pl, SimpleCommand *next)
{
    if (pl->ncmds >= MAX_PIPELINE) {
        fprintf(stderr, "%s: only one pipe per command line is supported\n", SHELL_NAME);
        return -1;
    }
    pl->cmd[pl->ncmds] = next;
    pl->ncmds++;
    return 0;
}

/* bt3lm en el pipeline da hysht8l fl background (&) */
void pipeline_set_background(Pipeline *pl)
{
    pl->background = 1;
}
