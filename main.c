/*
 * main.c - el loop el ra2esya bta3t el minishell
 *
 * bttb3 el prompt, bt2ra satr mn stdin, tdeeh ll parser, w b3d kda tnfz
 * elly etfhm mn el satr. el parser msh bynfz ay 7aga, hna bs elly bn2rr
 * nsh8l command aw n3ml set l variable.
 *
 * lw el user das Ctrl-D (EOF) bttl3 b ndafa, w lw fe syntax error btskip el satr bs.
 */

#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shell.h"

/* bn2fl el shell: n3ml flush ll output w nfdy el arena w n5rg */
void shell_exit(int status)
{
    fflush(NULL);
    arena_reset();
    exit(status);
}

/* esm el variable lazm ybd2 b 7rf aw '_' w ba2yh 7rof aw arqam aw '_' */
static int is_valid_name(const char *name)
{
    size_t i;

    if (name == NULL || name[0] == '\0')
        return 0;
    if (!(isalpha((unsigned char)name[0]) || name[0] == '_'))
        return 0;
    for (i = 1; name[i] != '\0'; i++) {
        if (!(isalnum((unsigned char)name[i]) || name[i] == '_'))
            return 0;
    }
    return 1;
}

/* NAME=value : btzwd aw t8yr variable fl environment bta3t el shell */
void shell_set_variable(const char *name, const char *value)
{
    if (name == NULL || value == NULL)
        return;
    if (!is_valid_name(name)) {
        fprintf(stderr, "%s: %s: not a valid variable name\n", SHELL_NAME, name);
        shell_set_status(1);
        return;
    }
    if (setenv(name, value, 1) != 0) {
        fprintf(stderr, "%s: %s: cannot set variable: %s\n",
                SHELL_NAME, name, strerror(errno));
        shell_set_status(1);
        return;
    }
    shell_set_status(0);
}

/* bnlom ay background child 5ls 3shan mayb2ash fe zombies */
static void reap_background_children(void)
{
    int status;

    while (waitpid(-1, &status, WNOHANG) > 0)
        ;
}

int main(void)
{
    char *line = NULL;
    size_t capacity = 0;
    int interactive = isatty(STDIN_FILENO);

    signal(SIGINT, SIG_IGN);   /* Ctrl-C may2flsh el shell nfso */
    signal(SIGQUIT, SIG_IGN);

    arena_init();

    for (;;) {
        ssize_t length;
        ParsedLine *parsed;

        reap_background_children();
        fputs(SHELL_PROMPT, stderr);
        fflush(stderr);

        length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (feof(stdin)) {           /* Ctrl-D: n5rg b ndafa */
                if (interactive)
                    fputc('\n', stderr);
                break;
            }
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            fprintf(stderr, "%s: read: %s\n", SHELL_NAME, strerror(errno));
            break;
        }

        /* lw el input gay mn script msh terminal, bntb3 el satr 3la stderr 3shan el log ykon wade7 */
        if (!interactive)
            fputs(line, stderr);

        /* lw a5r satr fl file msh by5ls b \n bnzwdlo \n 3shan el parser y3rf en el satr 5ls */
        if (length == 0 || line[length - 1] != '\n') {
            if ((size_t)length + 2 > capacity) {
                char *grown = realloc(line, (size_t)length + 2);

                if (grown == NULL) {
                    fprintf(stderr, "%s: out of memory\n", SHELL_NAME);
                    break;
                }
                line = grown;
                capacity = (size_t)length + 2;
            }
            line[length] = '\n';
            line[length + 1] = '\0';
        }

        if (parse_line(line) != 0) {
            arena_reset();      /* nms7 elly etbna mn el satr el bayz */
            continue;
        }

        parsed = parser_result();
        if (parsed->kind == LINE_ASSIGNMENT) {
            int i;

            for (i = 0; i < parsed->nassign; i++)
                shell_set_variable(parsed->assign_name[i], parsed->assign_value[i]);
        } else if (parsed->kind == LINE_PIPELINE && parsed->pipeline != NULL) {
            execute_pipeline(parsed->pipeline);
        }
        arena_reset();
    }

    free(line);
    shell_exit(shell_last_status);
    return 0;
}
