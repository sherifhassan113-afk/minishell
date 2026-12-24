/* builtins.c - cd, pwd and exit. */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"

int is_builtin(const struct command *cmd)
{
    if (cmd->argc == 0)
        return 0;
    return strcmp(cmd->argv[0], "cd") == 0 ||
           strcmp(cmd->argv[0], "pwd") == 0 ||
           strcmp(cmd->argv[0], "exit") == 0;
}

/* cd must run in the shell: a child could only change its own directory. */
static int builtin_cd(const struct command *cmd)
{
    char old[PATH_MAX], now[PATH_MAX];

    if (cmd->argc < 2) {
        fprintf(stderr, "minishell: cd: missing directory (usage: cd dir)\n");
        return 1;
    }
    if (cmd->argc > 2) {
        fprintf(stderr, "minishell: cd: too many arguments\n");
        return 1;
    }
    int have_old = getcwd(old, sizeof old) != NULL;
    if (chdir(cmd->argv[1]) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", cmd->argv[1], strerror(errno));
        return 1;
    }
    if (have_old)
        setenv("OLDPWD", old, 1);
    if (getcwd(now, sizeof now) != NULL)
        setenv("PWD", now, 1);
    return 0;
}

static int builtin_pwd(void)
{
    char path[PATH_MAX];

    if (getcwd(path, sizeof path) == NULL) {
        perror("minishell: pwd");
        return 1;
    }
    printf("%s\n", path);
    if (fflush(stdout) != 0) {
        perror("minishell: pwd");
        clearerr(stdout);
        return 1;
    }
    return 0;
}

/* exit [n] */
static int builtin_exit(const struct command *cmd, int *should_exit)
{
    int status = last_status;

    if (cmd->argc > 2) {
        fprintf(stderr, "minishell: exit: too many arguments\n");
        return 1;
    }
    if (cmd->argc == 2) {
        char *end;
        long number = strtol(cmd->argv[1], &end, 10);
        if (*end != '\0') {
            fprintf(stderr, "minishell: exit: %s: number required\n", cmd->argv[1]);
            status = 2;
        } else {
            status = (int)(number & 0xFF);
        }
    }
    *should_exit = 1;
    return status;
}

int run_builtin(const struct command *cmd, int *should_exit)
{
    if (strcmp(cmd->argv[0], "cd") == 0)
        return builtin_cd(cmd);
    if (strcmp(cmd->argv[0], "pwd") == 0)
        return builtin_pwd();
    return builtin_exit(cmd, should_exit);
}
