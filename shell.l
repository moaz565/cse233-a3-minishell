/*
 * shell.l - flex scanner for minishell
 *
 * splits the input line into tokens: WORD, PIPE, LT, GT, GTGT, AMP, ASSIGN, EOL.
 * skips spaces, tabs, and # comments. also expands $VAR and $?.
 * '=' is only returned as ASSIGN at the start of a NAME=value line,
 * otherwise it stays inside the WORD (so echo a=b or ls --color=auto work).
 */

%option noyywrap nounput noinput nodefault

%{
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"
#include "shell.tab.h"

/* flags to know if '=' is for NAME=value at start of the line */
static int line_start = 1;
static int need_eq = 0;
static int after_eq = 0;

/* called before parsing each new line to reset the flags */
void lexer_begin_line(void)
{
    line_start = 1;
    need_eq = 0;
    after_eq = 0;
}

/* checks if word starts with a valid variable name followed by '=' */
static int assign_name_len(const char *s)
{
    int i = 0;

    if (!(isalpha((unsigned char)s[0]) || s[0] == '_'))
        return 0;
    while (isalnum((unsigned char)s[i]) || s[i] == '_')
        i++;
    if (s[i] == '=')
        return i;
    return 0;
}

/* replaces $VAR and $? inside a word and returns a new malloc string */
static char *expand_vars(const char *raw)
{
    size_t cap = strlen(raw) + 64;
    size_t len = 0;
    char *out = malloc(cap);
    size_t i = 0;

    if (out == NULL) {
        perror("malloc");
        exit(1);
    }

    while (raw[i] != '\0') {
        char num[16];
        char name[256];
        const char *val = NULL;
        size_t vlen = 0;

        if (raw[i] == '$' && raw[i + 1] == '?') {
            snprintf(num, sizeof(num), "%d", last_status);
            val = num;
            i += 2;
        } else if (raw[i] == '$' && (isalpha((unsigned char)raw[i + 1]) || raw[i + 1] == '_')) {
            size_t k = 0;
            i++;
            while ((isalnum((unsigned char)raw[i]) || raw[i] == '_') && k < sizeof(name) - 1)
                name[k++] = raw[i++];
            name[k] = '\0';
            val = getenv(name); /* NULL if variable is not set */
        } else {
            name[0] = raw[i++];
            name[1] = '\0';
            val = name;
        }

        if (val != NULL) {
            vlen = strlen(val);
            if (len + vlen + 1 > cap) {
                while (len + vlen + 1 > cap)
                    cap *= 2;
                out = realloc(out, cap);
                if (out == NULL) {
                    perror("realloc");
                    exit(1);
                }
            }
            memcpy(out + len, val, vlen);
            len += vlen;
        }
    }

    out[len] = '\0';
    return out;
}
%}

WORD  [^ \t\r\n|&<>#]+

%%

[ \t\r]+        { /* ignore spaces and tabs */ }
#[^\n]*         { /* ignore comment until end of line */ }
\n              { lexer_begin_line(); return EOL; }
"|"             { line_start = 0; return PIPE; }
">>"            { line_start = 0; return GTGT; }
">"             { line_start = 0; return GT; }
"<"             { line_start = 0; return LT; }
"&"             { line_start = 0; return AMP; }
{WORD}          {
                    if (need_eq && yytext[0] == '=') {
                        /* return only '=' and put the value back for next scan */
                        need_eq = 0;
                        after_eq = 1;
                        yyless(1);
                        return ASSIGN;
                    }
                    if (after_eq) {
                        /* this is the value after '=', keep any extra '=' in it */
                        after_eq = 0;
                        yylval.str = expand_vars(yytext);
                        return WORD;
                    }
                    if (line_start) {
                        int n = assign_name_len(yytext);
                        line_start = 0;
                        if (n > 0) {
                            /* send variable name first, then '=' next time */
                            need_eq = 1;
                            yyless(n);
                            yylval.str = strdup(yytext);
                            if (yylval.str == NULL) {
                                perror("strdup");
                                exit(1);
                            }
                            return WORD;
                        }
                    }
                    yylval.str = expand_vars(yytext);
                    return WORD;
                }

%%
