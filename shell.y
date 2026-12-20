/*
 * shell.y - Bison grammar bta3 el minishell
 *
 * bybny el internal representation (SimpleCommand w Pipeline) mn 8er ma ynfz
 * ay command hna. main.c hya elly btsh8l el natega b3d ma el satr y5ls.
 */

%{
#include <stdio.h>
#include <stdlib.h>

#include "shell.h"

int  yylex(void);
void yyerror(const char *msg);
%}

%union {
    char          *str;
    SimpleCommand *cmd;
    Pipeline      *pl;
}

%token <str> WORD
%token EOL PIPE LT GT GTGT AMP ASSIGN

%type <pl>  pipeline
%type <cmd> command

/* lw 7sl syntax error, Bison byfdy el tokens w el structs elly etbnt */
%destructor { free($$); } WORD
%destructor { cmd_free($$); } command
%destructor { pipeline_free($$); } pipeline

%start input

%%

input:
    line
  ;

line:
    EOL                        { /* satr fady aw spaces bs */ }
  | WORD ASSIGN WORD EOL       { parser_set_assignment($1, $3); free($1); free($3); }
  | WORD ASSIGN EOL            { parser_set_assignment($1, ""); free($1); }
  | pipeline EOL               { parser_set_pipeline($1); }
  | pipeline AMP EOL           { $1->background = 1; parser_set_pipeline($1); }
  | error EOL                  { yyerrok; }
  ;

pipeline:
    command                    { $$ = pipeline_create($1); }
  | command PIPE command       { $$ = pipeline_create($1); pipeline_set_second($$, $3); }
  ;

command:
    WORD                       { $$ = cmd_create(); cmd_add_arg($$, $1); free($1); }
  | command WORD               { cmd_add_arg($1, $2); free($2); $$ = $1; }
  | command LT WORD            { cmd_set_input($1, $3); free($3); $$ = $1; }
  | command GT WORD            { cmd_set_output($1, $3, 0); free($3); $$ = $1; }
  | command GTGT WORD          { cmd_set_output($1, $3, 1); free($3); $$ = $1; }
  ;

%%

/* bttb3 syntax error w btsb el shell ykml sh8l */
void yyerror(const char *msg)
{
    (void)msg;
    if (!parser_has_error())
        fprintf(stderr, "%s: syntax error\n", SHELL_NAME);
    parser_mark_error();
}
