/*
 * main.c - main loop for minishell
 *
 * prints the prompt, reads a line, sends it to the parser, and runs it.
 * Ctrl-D exits cleanly, and syntax errors only skip that line.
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

/* free memory and exit the shell */
void shell_exit(int status)
{
    fflush(NULL);
    parser_cleanup();
    free(line_buf);
    line_buf = NULL;
    exit(status);
}

/* clean up finished background children so there are no zombies */
static void reap_zombies(void)
{
    int status;
    while (waitpid(-1, &status, WNOHANG) > 0)
        ;
}

int main(void)
{
    int interactive = isatty(STDIN_FILENO);

    signal(SIGINT, SIG_IGN);   /* do not close shell on Ctrl-C */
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

        /* add newline if last line in input does not have one */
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
