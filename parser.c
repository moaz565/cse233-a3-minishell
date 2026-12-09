/*
 * parser.c - el wasta ben el loop f main.c w el parser bta3 Flex/Bison
 *
 * parse_line() btdy satr wa7d ll scanner b yy_scan_string() w tsh8l yyparse()
 * w tsgl el natega f current_line. el parser msh bynfz ay 7aga bnfs-ho, hwa bs
 * bybny el ParsedLine w main.c hwa elly by2rr ynfez eh.
 */

#include <stdio.h>
#include <string.h>

#include "shell.h"

/* functions tal3a men el file elly Flex by3mlo */
typedef struct yy_buffer_state *YY_BUFFER_STATE;
extern YY_BUFFER_STATE yy_scan_string(const char *text);
extern void yy_delete_buffer(YY_BUFFER_STATE buffer);

/* mawgoda f shell.l 3shan trst el state bta3 kol satr */
extern void lexer_begin_line(void);

/* tal3a men Bison */
extern int yyparse(void);

static ParsedLine current_line;
static int        error_reported;

/* bnfd2 el state abl ma nbda parse l satr gded */
void parser_begin(void)
{
    memset(&current_line, 0, sizeof current_line);
    current_line.kind = LINE_EMPTY;
    error_reported = 0;
}

void parser_note_error(void)
{
    error_reported = 1;
}

int parser_error_seen(void)
{
    return error_reported;
}

/*
 * lma el pipeline y5ls parsing: lw kan fe NAME=value abl el command
 * bn7othom 3la awl command 3shan ysht8lo fl child process bs (zy LANG=C sort)
 */
void parser_emit_pipeline(Pipeline *pl)
{
    int i;

    if (pl == NULL)
        return;
    for (i = 0; i < current_line.nassign; i++) {
        SimpleCommand *first = pl->cmd[0];

        first->env_name[first->nenv] = current_line.assign_name[i];
        first->env_value[first->nenv] = current_line.assign_value[i];
        first->nenv++;
    }
    current_line.nassign = 0;
    current_line.kind = LINE_PIPELINE;
    current_line.pipeline = pl;
}

/* bnsgl assignment wa7d mn elly gom f awl el satr */
void parser_add_assignment(char *name, char *value)
{
    if (current_line.nassign >= MAX_ENV) {
        fprintf(stderr, "%s: too many assignments (limit %d)\n", SHELL_NAME, MAX_ENV);
        parser_note_error();
        return;
    }
    current_line.assign_name[current_line.nassign] = name;
    current_line.assign_value[current_line.nassign] = value;
    current_line.nassign++;
}

/* el satr kolo kan assignments bs f main() hya elly httb2hm fl shell */
void parser_emit_assignments(void)
{
    current_line.kind = LINE_ASSIGNMENT;
}

ParsedLine *parser_result(void)
{
    return &current_line;
}

/*
 * bt3ml parse l satr wa7d. btrg3 0 lw kol 7aga tmam, w -1 lw fe syntax error
 * (w btkon el resala etb3t 5las).
 */
int parse_line(const char *text)
{
    YY_BUFFER_STATE buffer;
    int status;

    parser_begin();
    lexer_begin_line();
    buffer = yy_scan_string(text);
    if (buffer == NULL) {
        fprintf(stderr, "%s: cannot scan command line\n", SHELL_NAME);
        return -1;
    }
    status = yyparse();
    yy_delete_buffer(buffer);

    if (status != 0 || error_reported)
        return -1;
    return 0;
}
