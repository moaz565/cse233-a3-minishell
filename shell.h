/*
 * shell.h - structs and function declarations shared by all files
 */

#ifndef MINISHELL_SHELL_H
#define MINISHELL_SHELL_H

#define SHELL_NAME   "minishell"
#define SHELL_PROMPT "minishell> "
#define MAX_ARGS     256

/* data for one command with its args and redirection files */
typedef struct {
    char *argv[MAX_ARGS + 1];  /* ends with NULL, argv[0] is program name */
    int   argc;
    char *in_file;             /* file for < */
    char *out_file;            /* file for > or >> */
    int   append;              /* 1 if >>, 0 if > */
} SimpleCommand;

/* one input line: 1 command or 2 commands with a pipe */
typedef struct {
    SimpleCommand *cmds[2];
    int ncmds;
    int background;            /* 1 if line ends with & */
} Pipeline;

/* type of line after parsing */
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
