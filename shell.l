%{
/* shell.l - scanner: turns one command line into tokens for shell.y. */
#include <string.h>
#include "command.h"
#include "parser.tab.h"
%}

%option noyywrap nounput noinput

/* LINESTART: beginning of a line, where NAME=value is an assignment.
 * EQUALS:    just read NAME, the '=' comes next.
 * VALUE:     just read '=', an attached value may follow.
 * Elsewhere '=' is a normal character (so "ls --color=auto" works). */
%x LINESTART EQUALS VALUE

NAME    [A-Za-z_][A-Za-z0-9_]*
WORD    [^ \t\r\n|<>&#][^ \t\r\n|<>&]*

%%

<LINESTART>[ \t\r]+     { /* skip leading blanks */ }
<LINESTART>{NAME}/"="   { yylval.str = strdup(yytext); BEGIN(EQUALS); return NAME; }
<LINESTART>.|\n         { yyless(0); BEGIN(INITIAL); }

<EQUALS>"="             { BEGIN(VALUE); return ASSIGN; }

<VALUE>[^ \t\r\n|<>&]+  { yylval.str = expand_variables(yytext); BEGIN(INITIAL); return VALUE_TEXT; }
<VALUE>.|\n             { yyless(0); BEGIN(INITIAL); }

[ \t\r]+                { /* ignore whitespace between tokens */ }
"#".*                   { /* ignore comments */ }
">>"                    { return APPEND; }
">"                     { return GREAT; }
"<"                     { return LESS; }
"|"                     { return PIPE; }
"&"                     { return AMP; }
\n                      { return NEWLINE; }
{WORD}                  { yylval.str = expand_variables(yytext); return WORD; }

%%

/* Make the scanner read from a string (one full command line). */
void scanner_start(const char *text)
{
    yy_scan_string(text);
    BEGIN(LINESTART);
}

/* Free the scanner's buffers after each line. */
void scanner_finish(void)
{
    yylex_destroy();
}
