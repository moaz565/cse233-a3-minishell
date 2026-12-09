/*
 * shell.l - Flex scanner bta3 el minishell
 *
 * by2sm el satr l tokens 3shan el Bison parser:
 *   WORD   ay kelma mfhash masafat aw operators
 *   PIPE   |
 *   LT     <
 *   GT     >
 *   GTGT   >>
 *   AMP    &
 *   ASSIGN =
 *   EOL    nehayt el satr
 *
 * bytnsh el spaces/tabs w ay comment bybd2 b #.
 * lma bytl3 WORD bykon m3mlo expand l $VAR w $? gahz.
 * el '=' bytl3 ASSIGN bs lw kan f NAME=value f awl el satr abl el command,
 * ay '=' tany byfdl goz2 mn el WORD 3ady (zy echo a=b aw --color=auto).
 */

%option noyywrap nounput noinput nodefault

%{
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"
#include "shell.tab.h"

/*
 * state bta3 kol satr:
 *   prefix_ok     lesa f awl el satr abl el command, f NAME=value tt7sb assignment
 *   expect_assign etfslna esm el variable w mstnyen el '=' b3do
 *   after_assign  el kelma el gaya hya el value bta3t el assignment
 */
static int prefix_ok = 1;
static int expect_assign = 0;
static int after_assign = 0;

/* bttnada mn parse_line() abl kol satr gded */
void lexer_begin_line(void)
{
    prefix_ok = 1;
    expect_assign = 0;
    after_assign = 0;
}

/* lw raw bybd2 b NAME= byrg3 tol el NAME, lw la byrg3 0 */
static size_t assignment_name_length(const char *raw)
{
    size_t n = 0;

    if (!(isalpha((unsigned char)raw[0]) || raw[0] == '_'))
        return 0;
    while (isalnum((unsigned char)raw[n]) || raw[n] == '_')
        n++;
    return (raw[n] == '=') ? n : 0;
}

/* ay operator by5ls el assignment prefix */
#define TOKEN(t) do { prefix_ok = 0; return (t); } while (0)

/* buffer so8yr bykbr lwa7do w e7na bn3ml expand l kelma */
typedef struct {
    char  *data;
    size_t length;
    size_t capacity;
} WordBuffer;

static void buffer_init(WordBuffer *buffer)
{
    buffer->capacity = 32;
    buffer->length = 0;
    buffer->data = malloc(buffer->capacity);
    if (buffer->data == NULL) {
        fprintf(stderr, "%s: out of memory\n", SHELL_NAME);
        exit(1);
    }
    buffer->data[0] = '\0';
}

static void buffer_reserve(WordBuffer *buffer, size_t extra)
{
    size_t needed = buffer->length + extra + 1;

    if (needed <= buffer->capacity)
        return;
    while (buffer->capacity < needed)
        buffer->capacity *= 2;
    buffer->data = realloc(buffer->data, buffer->capacity);
    if (buffer->data == NULL) {
        fprintf(stderr, "%s: out of memory\n", SHELL_NAME);
        exit(1);
    }
}

static void buffer_append_char(WordBuffer *buffer, char c)
{
    buffer_reserve(buffer, 1);
    buffer->data[buffer->length++] = c;
    buffer->data[buffer->length] = '\0';
}

static void buffer_append_text(WordBuffer *buffer, const char *text)
{
    size_t length = strlen(text);

    buffer_reserve(buffer, length);
    memcpy(buffer->data + buffer->length, text, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
}

/*
 * btfok $NAME w $? gwa el kelma. lw el variable msh m3rf btt7t fady "".
 * el natega btt7gz fl arena.
 */
static char *expand_word(const char *raw)
{
    WordBuffer buffer;
    size_t i = 0;

    buffer_init(&buffer);
    while (raw[i] != '\0') {
        if (raw[i] == '$' && raw[i + 1] == '?') {
            char number[16];

            snprintf(number, sizeof number, "%d", shell_last_status);
            buffer_append_text(&buffer, number);
            i += 2;
            continue;
        }
        if (raw[i] == '$' && (isalpha((unsigned char)raw[i + 1]) || raw[i + 1] == '_')) {
            char name[256];
            size_t used = 0;
            size_t j = i + 1;
            const char *value;

            while ((isalnum((unsigned char)raw[j]) || raw[j] == '_') && used < sizeof name - 1)
                name[used++] = raw[j++];
            name[used] = '\0';
            value = getenv(name);
            if (value != NULL)
                buffer_append_text(&buffer, value);
            i = j;
            continue;
        }
        buffer_append_char(&buffer, raw[i]);
        i++;
    }

    {
        char *expanded = arena_strdup(buffer.data);

        free(buffer.data);
        return expanded;
    }
}
%}

WORD  [^ \t\r\n|&<>#]+

%%

[ \t\r]+        { /* bnshyl el masafat w el tabs */ }
#[^\n]*         { /* comment: bn3mlo ignore l a5r el satr */ }
\n              { lexer_begin_line(); return EOL; }
"|"             { TOKEN(PIPE); }
">>"            { TOKEN(GTGT); }
">"             { TOKEN(GT); }
"<"             { TOKEN(LT); }
"&"             { TOKEN(AMP); }
{WORD}          {
                    size_t name_length = assignment_name_length(yytext);

                    if (expect_assign && yytext[0] == '=') {
                        /* el '=' bta3t NAME=value */
                        expect_assign = 0;
                        if (yyleng == 1) {
                            return ASSIGN_EMPTY;        /* NAME= mn 8er value */
                        }
                        after_assign = 1;
                        yyless(1);                      /* nrg3 el value ll scanner */
                        return ASSIGN;
                    }
                    if (after_assign) {
                        /* el value nfsha 7ta lw shaklha zy NAME=value */
                        after_assign = 0;
                        yylval.str = expand_word(yytext);
                        return WORD;
                    }
                    if (prefix_ok && name_length > 0) {
                        /* NAME=value abl el command: nrg3 el NAME dlw2ty w nseb el '=' ll mra el gaya */
                        expect_assign = 1;
                        yyless((int)name_length);
                        yylval.str = arena_strdup(yytext);
                        return WORD;
                    }
                    prefix_ok = 0;                      /* da esm el command aw arg */
                    yylval.str = expand_word(yytext);
                    return WORD;
                }

%%
