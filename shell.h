/*
 * shell.h - el definitions w el prototypes el moshtrka ben kol el files
 *
 * el mashro3 mt2sm l:
 *   shell.l / shell.y   scanner w parser b Flex w Bison
 *   command.c           memory arena w el structs bta3t el commands
 *   parser.c            byrbot ben main.c w el parser
 *   executor.c          fork, execvp, dup2, pipe, waitpid
 *   builtins.c          cd, pwd, exit, help
 *   main.c              el loop el ra2esya w el prompt
 */

#ifndef MINISHELL_SHELL_H
#define MINISHELL_SHELL_H

#include <stddef.h>

#define SHELL_NAME   "minishell"
#define SHELL_PROMPT "minishell> "

#define MAX_ARGS     256   /* akbr 3dd arguments ll command el wa7d */
#define MAX_PIPELINE 2     /* pipe wa7da bs (commandain) */
#define MAX_ENV      32    /* akbr 3dd variables abl el command */

/* struct bta3 command wa7d bl args w el redirection bta3o */
typedef struct {
    char *argv[MAX_ARGS + 1];  /* a5ro NULL w argv[0] hwa esm el program */
    int   argc;
    char *in_path;             /* file bta3 < lw mawgod */
    char *out_path;            /* file bta3 > aw >> lw mawgod */
    int   append;              /* 1 lw >> , 0 lw > */
    char *env_name[MAX_ENV];   /* NAME=value elly abl el command ll child bs */
    char *env_value[MAX_ENV];
    int   nenv;
} SimpleCommand;

/* el satr kolo: command wa7d aw 2 commands benhom pipe */
typedef struct {
    SimpleCommand *cmd[MAX_PIPELINE];
    int ncmds;
    int background;            /* 1 lw el satr a5ro & */
} Pipeline;

/* no3 el satr b3d ma yt3mlo parse */
typedef enum {
    LINE_EMPTY = 0,
    LINE_PIPELINE,
    LINE_ASSIGNMENT
} LineKind;

typedef struct {
    LineKind   kind;
    Pipeline  *pipeline;
    char      *assign_name[MAX_ENV];   /* el assignments elly f awl el satr */
    char      *assign_value[MAX_ENV];
    int        nassign;
} ParsedLine;

/* functions bta3t command.c */
void  arena_init(void);
void *arena_alloc(size_t size);
char *arena_strdup(const char *text);
void  arena_reset(void);

SimpleCommand *cmd_create(void);
int  cmd_add_arg(SimpleCommand *cmd, const char *arg);
int  cmd_set_input(SimpleCommand *cmd, const char *path);
int  cmd_set_output(SimpleCommand *cmd, const char *path, int append);
Pipeline *pipeline_create(SimpleCommand *first);
int  pipeline_append(Pipeline *pl, SimpleCommand *next);
void pipeline_set_background(Pipeline *pl);

/* functions bta3t parser.c */
int   parse_line(const char *text);
ParsedLine *parser_result(void);
void  parser_begin(void);
void  parser_note_error(void);
int   parser_error_seen(void);
void  parser_emit_pipeline(Pipeline *pl);
void  parser_add_assignment(char *name, char *value);
void  parser_emit_assignments(void);

/* functions bta3t executor.c */
extern int shell_last_status;
void shell_set_status(int status);
int  execute_pipeline(Pipeline *pl);

/* functions bta3t builtins.c */
int builtin_lookup(const char *name);
int builtin_run(SimpleCommand *cmd);

/* functions bta3t main.c */
void shell_exit(int status);
void shell_set_variable(const char *name, const char *value);

#endif /* MINISHELL_SHELL_H */
