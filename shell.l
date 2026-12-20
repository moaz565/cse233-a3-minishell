/*
 * shell.l - Flex scanner bta3 el minishell
 *
 * by2sm el satr l tokens: WORD, PIPE, LT, GT, GTGT, AMP, ASSIGN, EOL
 * w bytnsh el spaces/tabs w el comments (#), w byfok $VAR w $?.
 */

%option noyywrap nounput noinput nodefault

%{
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"
#include "shell.tab.h"

/* btfok $VAR w $? gwa el kelma, w btrg3 string gded b malloc */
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
            val = getenv(name); /* NULL lw el variable msh mawgod */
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

WORD  [^ \t\r\n|&<>#=]+

%%

[ \t\r]+        { /* bnshyl el masafat w el tabs */ }
#[^\n]*         { /* comment l a5r el satr */ }
\n              { return EOL; }
"|"             { return PIPE; }
">>"            { return GTGT; }
">"             { return GT; }
"<"             { return LT; }
"&"             { return AMP; }
"="             { return ASSIGN; }
{WORD}          {
                    yylval.str = expand_vars(yytext);
                    return WORD;
                }

%%
