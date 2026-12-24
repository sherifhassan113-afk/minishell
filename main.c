/* main.c - the shell loop: prompt, read a line, parse it, execute it. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "command.h"
#include "executor.h"
#include "parser.tab.h"

/* Defined in shell.l */
void scanner_start(const char *text);
void scanner_finish(void);

/* Parse one line with Lex/Yacc. Returns NULL if empty or invalid. */
static struct line *parse(const char *text)
{
    struct line *line = NULL;

    scanner_start(text);
    if (yyparse(&line) != 0) {
        line = NULL;
        last_status = 2;        /* syntax error */
    }
    scanner_finish();
    return line;
}

int main(void)
{
    char *text = NULL;
    size_t capacity = 0;
    int should_exit = 0;
    int interactive = isatty(STDIN_FILENO);

    signal(SIGINT, SIG_IGN);            /* Ctrl-C must not kill the shell */
    setvbuf(stdin, NULL, _IONBF, 0);    /* leave unread input for children */

    while (!should_exit) {
        while (waitpid(-1, NULL, WNOHANG) > 0)
            ;                           /* clean up finished background jobs */

        if (interactive) {
            printf("minishell> ");
            fflush(stdout);
        }
        ssize_t length = getline(&text, &capacity, stdin);
        if (length < 0) {               /* Ctrl-D */
            if (interactive)
                printf("\n");
            break;
        }
        /* The grammar expects every line to end with a newline. */
        if (length == 0 || text[length - 1] != '\n') {
            char *fixed = malloc((size_t)length + 2);
            if (fixed == NULL)
                break;
            memcpy(fixed, text, (size_t)length);
            strcpy(fixed + length, "\n");
            free(text);
            text = fixed;
            capacity = (size_t)length + 2;
        }

        struct line *line = parse(text);
        if (line != NULL) {
            execute_line(line, &should_exit);
            line_free(line);
        }
    }
    free(text);
    return last_status;
}
