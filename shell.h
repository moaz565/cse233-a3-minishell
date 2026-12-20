/*
 * shell.h - el definitions w el prototypes el moshtrka ben kol el files
 */

#ifndef MINISHELL_SHELL_H
#define MINISHELL_SHELL_H

#define SHELL_NAME   "minishell"
#define SHELL_PROMPT "minishell> "
#define MAX_ARGS     256

/* struct bta3 command wa7d bl args w el redirection files bta3o */
typedef struct {
    char *argv[MAX_ARGS + 1];  /* a5ro NULL, argv[0] hwa esm el program */
    int   argc;
    char *in_file;             /* < file */
    char *out_file;            /* > aw >> file */
    int   append;              /* 1 lw >> , 0 lw > */
} SimpleCommand;

/* el satr kolo: command wa7d aw 2 commands benhom pipe */
typedef struct {
    SimpleCommand *cmds[2];
    int ncmds;
    int background;            /* 1 lw el satr a5ro & */
} Pipeline;

/* no3 el satr b3d el parsing */
typedef enum {
    LINE_EMPTY = 0,
    LINE_PIPELINE,
    LINE_ASSIGNMENT
} LineKind;

typedef struct {
    LineKind  kind;
    Pipeline *pipeline;
    char     *var_name;
    char     *var_value;
} ParsedLine;

/* command.c */
SimpleCommand *cmd_create(void);
void cmd_add_arg(SimpleCommand *cmd, const char *arg);
void cmd_set_input(SimpleCommand *cmd, const char *path);
void cmd_set_output(SimpleCommand *cmd, const char *path, int append);
void cmd_free(SimpleCommand *cmd);

Pipeline *pipeline_create(SimpleCommand *first);
void pipeline_set_second(Pipeline *pl, SimpleCommand *second);
void pipeline_free(Pipeline *pl);

/* parser.c */
int  parse_line(const char *text);
ParsedLine *parser_result(void);
void parser_set_pipeline(Pipeline *pl);
void parser_set_assignment(const char *name, const char *value);
void parser_mark_error(void);
int  parser_has_error(void);
void parser_cleanup(void);

/* executor.c */
extern int last_status;
int execute_pipeline(Pipeline *pl);

/* builtins.c */
int is_builtin(const char *name);
int run_builtin(SimpleCommand *cmd);

/* main.c */
void shell_exit(int status);

#endif
