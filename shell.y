%{
/* shell.y - grammar. The actions only BUILD a struct line;
 * nothing is executed here (executor.c does that). */
#include <stdio.h>
#include <stdlib.h>
#include "command.h"

int yylex(void);
static void yyerror(struct line **out, const char *message);
%}

%define parse.error verbose
%parse-param { struct line **out }

%code requires { #include "command.h" }

%union {
    char *str;
    struct command *cmd;
    struct line *line;
}

%token <str> WORD "word" NAME "name" VALUE_TEXT "value"
%token ASSIGN "=" PIPE "|" LESS "<" GREAT ">" APPEND ">>" AMP "&" NEWLINE "newline"

%type <cmd> command
%type <line> pipeline job

/* Free half-built objects when there is a syntax error (no leaks). */
%destructor { free($$); } <str>
%destructor { command_free($$); } <cmd>
%destructor { line_free($$); } <line>

%%

input
    : NEWLINE                   { *out = NULL; }        /* empty line */
    | job NEWLINE               { *out = $1; }
    | NAME ASSIGN NEWLINE       { *out = line_assignment($1, NULL); }
    | NAME ASSIGN VALUE_TEXT NEWLINE
                                { *out = line_assignment($1, $3); }
    ;

job
    : pipeline                  { $$ = $1; }
    | pipeline AMP              { $$ = $1; $$->background = 1; }
    ;

pipeline
    : command                   { $$ = line_new($1, NULL); }
    | command PIPE command      { $$ = line_new($1, $3); }
    ;

command
    : WORD                      { $$ = command_new(); command_add_arg($$, $1); }
    | LESS WORD                 { $$ = command_new(); command_set_input($$, $2); }
    | GREAT WORD                { $$ = command_new(); command_set_output($$, $2, 0); }
    | APPEND WORD               { $$ = command_new(); command_set_output($$, $2, 1); }
    | command WORD              { $$ = $1; command_add_arg($$, $2); }
    | command LESS WORD         { $$ = $1; command_set_input($$, $3); }
    | command GREAT WORD        { $$ = $1; command_set_output($$, $3, 0); }
    | command APPEND WORD       { $$ = $1; command_set_output($$, $3, 1); }
    ;

%%

/* Called by Bison on a syntax error; the main loop then continues. */
static void yyerror(struct line **out, const char *message)
{
    (void)out;
    fprintf(stderr, "minishell: %s\n", message);
}
