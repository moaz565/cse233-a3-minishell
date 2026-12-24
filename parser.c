/*
 * parser.c - connects main.c with the flex/bison parser
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

typedef struct yy_buffer_state *YY_BUFFER_STATE;
extern YY_BUFFER_STATE yy_scan_string(const char *text);
extern void yy_delete_buffer(YY_BUFFER_STATE buffer);
extern void lexer_begin_line(void);
extern int yyparse(void);

static ParsedLine result;
static int        saw_error;

void parser_mark_error(void)
{
    saw_error = 1;
}

int parser_has_error(void)
{
    return saw_error;
}

void parser_set_pipeline(Pipeline *pl)
{
    result.kind = LINE_PIPELINE;
    result.pipeline = pl;
}

void parser_set_assignment(const char *name, const char *value)
{
    result.kind = LINE_ASSIGNMENT;
    result.var_name = strdup(name);
    result.var_value = strdup(value);
}

/* free memory used by the current parsed line */
void parser_cleanup(void)
{
    pipeline_free(result.pipeline);
    free(result.var_name);
    free(result.var_value);
    memset(&result, 0, sizeof(result));
}

ParsedLine *parser_result(void)
{
    return &result;
}

/* parse one line, return 0 if ok or -1 if there is a syntax error */
int parse_line(const char *text)
{
    YY_BUFFER_STATE buf;
    int rc;

    memset(&result, 0, sizeof(result));
    result.kind = LINE_EMPTY;
    saw_error = 0;
    lexer_begin_line();

    buf = yy_scan_string(text);
    if (buf == NULL) {
        fprintf(stderr, "%s: cannot scan line\n", SHELL_NAME);
        return -1;
    }
    rc = yyparse();
    yy_delete_buffer(buf);

    if (rc != 0 || saw_error) {
        parser_cleanup();
        return -1;
    }
    return 0;
}
