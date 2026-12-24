/* command.h - data structures passed from the parser to the executor. */
#ifndef COMMAND_H
#define COMMAND_H

/* One simple command, e.g. "sort -r < in.txt > out.txt". */
struct command {
    char **argv;        /* NULL-terminated argument list for execvp */
    int argc;
    char *infile;       /* file after '<', or NULL */
    char *outfile;      /* file after '>' or '>>', or NULL */
    int append;         /* 1 for '>>' */
};

/* One whole command line. */
struct line {
    struct command *first;
    struct command *second;     /* right side of '|', or NULL */
    int background;             /* line ended with '&' */
    char *name;                 /* set only for NAME=value */
    char *value;
};

/* Exit status of the last command, readable as $? */
extern int last_status;

/* Returns a new string with $VAR, ${VAR} and $? replaced. */
char *expand_variables(const char *text);

struct command *command_new(void);
void command_add_arg(struct command *cmd, char *word);
void command_set_input(struct command *cmd, char *file);
void command_set_output(struct command *cmd, char *file, int append);
void command_free(struct command *cmd);

struct line *line_new(struct command *first, struct command *second);
struct line *line_assignment(char *name, char *value);
void line_free(struct line *line);

#endif
