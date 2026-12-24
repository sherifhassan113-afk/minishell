/* command.c - create and free command structures, expand variables. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"

int last_status = 0;

/* realloc that stops the program if memory runs out. */
static void *resize(void *ptr, size_t size)
{
    void *result = realloc(ptr, size);
    if (result == NULL) {
        perror("minishell");
        exit(1);
    }
    return result;
}

/* Append n bytes of src to the growing string *dst. */
static void append_text(char **dst, size_t *len, const char *src, size_t n)
{
    *dst = resize(*dst, *len + n + 1);
    memcpy(*dst + *len, src, n);
    *len += n;
    (*dst)[*len] = '\0';
}

char *expand_variables(const char *text)
{
    char *result = NULL;
    size_t len = 0;
    const char *p = text;

    append_text(&result, &len, "", 0);
    while (*p != '\0') {
        if (p[0] == '$' && p[1] == '?') {
            char number[16];
            snprintf(number, sizeof number, "%d", last_status);
            append_text(&result, &len, number, strlen(number));
            p += 2;
            continue;
        }
        if (p[0] == '$') {
            int braces = (p[1] == '{');
            const char *start = p + 1 + braces;
            const char *end = start;

            if (isalpha((unsigned char)*end) || *end == '_')
                while (isalnum((unsigned char)*end) || *end == '_')
                    end++;

            if (end > start && (!braces || *end == '}')) {
                char *name = strndup(start, (size_t)(end - start));
                const char *value = getenv(name);
                if (value != NULL)          /* undefined -> empty string */
                    append_text(&result, &len, value, strlen(value));
                free(name);
                p = end + braces;
                continue;
            }
        }
        append_text(&result, &len, p, 1);   /* ordinary character */
        p++;
    }
    return result;
}

struct command *command_new(void)
{
    struct command *cmd = resize(NULL, sizeof *cmd);
    memset(cmd, 0, sizeof *cmd);
    cmd->argv = resize(NULL, sizeof *cmd->argv);
    cmd->argv[0] = NULL;
    return cmd;
}

void command_add_arg(struct command *cmd, char *word)
{
    if (word[0] == '\0') {          /* an undefined $VAR adds no argument */
        free(word);
        return;
    }
    cmd->argv = resize(cmd->argv, (size_t)(cmd->argc + 2) * sizeof *cmd->argv);
    cmd->argv[cmd->argc++] = word;
    cmd->argv[cmd->argc] = NULL;
}

void command_set_input(struct command *cmd, char *file)
{
    free(cmd->infile);              /* the last redirection wins */
    cmd->infile = file;
}

void command_set_output(struct command *cmd, char *file, int append)
{
    free(cmd->outfile);
    cmd->outfile = file;
    cmd->append = append;
}

void command_free(struct command *cmd)
{
    if (cmd == NULL)
        return;
    for (int i = 0; i < cmd->argc; i++)
        free(cmd->argv[i]);
    free(cmd->argv);
    free(cmd->infile);
    free(cmd->outfile);
    free(cmd);
}

struct line *line_new(struct command *first, struct command *second)
{
    struct line *line = resize(NULL, sizeof *line);
    memset(line, 0, sizeof *line);
    line->first = first;
    line->second = second;
    return line;
}

struct line *line_assignment(char *name, char *value)
{
    struct line *line = line_new(NULL, NULL);
    line->name = name;
    line->value = value;
    return line;
}

void line_free(struct line *line)
{
    if (line == NULL)
        return;
    command_free(line->first);
    command_free(line->second);
    free(line->name);
    free(line->value);
    free(line);
}
