/*
 * main.c - el loop el ra2esya bta3t el minishell
 *
 * bttb3 el prompt, bt2ra satr mn stdin, tb3to ll parser, w tnfz elly reg3.
 * Ctrl-D (EOF) by2fl el shell b ndafa, w ay syntax error byskip el satr bs.
 */

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shell.h"

static char  *line_buf = NULL;
static size_t line_cap = 0;

/* byfdy kol el memory w by2fl el shell */
void shell_exit(int status)
{
    fflush(NULL);
    parser_cleanup();
    free(line_buf);
    line_buf = NULL;
    exit(status);
}

/* bnlom ay background child 5ls 3shan mayb2ash zombie */
static void reap_zombies(void)
{
    int status;
    while (waitpid(-1, &status, WNOHANG) > 0)
        ;
}

int main(void)
{
    int interactive = isatty(STDIN_FILENO);

    signal(SIGINT, SIG_IGN);   /* Ctrl-C may2flsh el shell */
    signal(SIGQUIT, SIG_IGN);

    for (;;) {
        ssize_t len;
        ParsedLine *parsed;

        reap_zombies();
        fputs(SHELL_PROMPT, stderr);
        fflush(stderr);

        len = getline(&line_buf, &line_cap, stdin);
        if (len < 0) {
            if (feof(stdin)) {
                if (interactive)
                    fputc('\n', stderr);
                break;
            }
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            perror("getline");
            break;
        }

        if (!interactive)
            fputs(line_buf, stderr);

        /* lw a5r satr msh by5ls b \n, bnzwd \n 3shan el parser y2fl el satr */
        if (len == 0 || line_buf[len - 1] != '\n') {
            if ((size_t)len + 2 > line_cap) {
                char *tmp = realloc(line_buf, (size_t)len + 2);
                if (tmp == NULL) {
                    perror("realloc");
                    break;
                }
                line_buf = tmp;
                line_cap = (size_t)len + 2;
            }
            line_buf[len] = '\n';
            line_buf[len + 1] = '\0';
        }

        if (parse_line(line_buf) != 0)
            continue;

        parsed = parser_result();
        if (parsed->kind == LINE_ASSIGNMENT) {
            if (setenv(parsed->var_name, parsed->var_value, 1) != 0) {
                perror("setenv");
                last_status = 1;
            } else {
                last_status = 0;
            }
        } else if (parsed->kind == LINE_PIPELINE && parsed->pipeline != NULL) {
            execute_pipeline(parsed->pipeline);
        }

        parser_cleanup();
    }

    shell_exit(last_status);
    return 0;
}
