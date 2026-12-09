/*
 * shell.y - Bison grammar bta3 el minishell
 *
 * el rules bt2sm el satr l:
 *   - satr fady
 *   - assignments f awl el satr (NAME=value)
 *   - pipeline (command wa7d aw command | command) w momkn y5ls b &
 *
 * el parser actions btbny el structs bs (SimpleCommand w Pipeline), msh
 * btnfz ay command hna. b3d ma el satr y5ls main.c hwa elly bysh8lo.
 */

%{
#include <stdio.h>

#include "shell.h"

int  yylex(void);
void yyerror(const char *message);
%}

%union {
    char          *str;
    SimpleCommand *cmd;
    Pipeline      *pl;
}

%token <str> WORD
%token EOL PIPE LT GT GTGT AMP ASSIGN ASSIGN_EMPTY

%type <pl>  pipeline
%type <cmd> command

%start input

%%

input:
    line
  ;

line:
    EOL                          { /* satr fady aw spaces bs: mafesh 7aga tt3ml */ }
  | pipeline EOL                 { parser_emit_pipeline($1); }
  | pipeline AMP EOL             { pipeline_set_background($1); parser_emit_pipeline($1); }
  | assignments EOL              { parser_emit_assignments(); }
  | assignments pipeline EOL     { parser_emit_pipeline($2); }
  | assignments pipeline AMP EOL { pipeline_set_background($2); parser_emit_pipeline($2); }
  | error EOL                    { yyerrok; }
  ;

assignments:
    assignment
  | assignments assignment
  ;

assignment:
    WORD ASSIGN WORD             { parser_add_assignment($1, $3); }
  | WORD ASSIGN_EMPTY            { parser_add_assignment($1, ""); }
  ;

pipeline:
    command                { $$ = pipeline_create($1); }
  | command PIPE command   { $$ = pipeline_create($1); pipeline_append($$, $3); }
  ;

command:
    WORD                   { $$ = cmd_create(); cmd_add_arg($$, $1); }
  | command WORD           { cmd_add_arg($1, $2); $$ = $1; }
  | command LT WORD        { cmd_set_input($1, $3); $$ = $1; }
  | command GT WORD        { cmd_set_output($1, $3, 0); $$ = $1; }
  | command GTGT WORD      { cmd_set_output($1, $3, 1); $$ = $1; }
  ;

%%

/*
 * yyerror - bttb3 syntax error w btslm el ta7kom l main loop tany
 * 3shan el shell may2flsh lma el user yktb 7aga 8lt.
 */
void yyerror(const char *message)
{
    (void)message;
    if (!parser_error_seen())
        fprintf(stderr, "%s: syntax error\n", SHELL_NAME);
    parser_note_error();
}
