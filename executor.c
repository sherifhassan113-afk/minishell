/* executor.c - fork, exec, redirection, pipes and waiting. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtins.h"
#include "executor.h"

/* Open path and make it replace target_fd (stdin or stdout). */
static int redirect(const char *path, int flags, int target_fd)
{
    int fd = open(path, flags, 0644);
    if (fd < 0) {
        fprintf(stderr, "minishell: %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (fd != target_fd) {
        if (dup2(fd, target_fd) < 0) {
            perror("minishell: dup2");
            close(fd);
            return -1;
        }
        close(fd);              /* the copy is enough: avoid leaks */
    }
    return 0;
}

static int apply_redirections(const struct command *cmd)
{
    if (cmd->infile != NULL &&
        redirect(cmd->infile, O_RDONLY, STDIN_FILENO) < 0)
        return -1;
    if (cmd->outfile != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        if (redirect(cmd->outfile, flags, STDOUT_FILENO) < 0)
            return -1;
    }
    return 0;
}

/* Runs inside a child process and never returns. */
static void run_child(const struct command *cmd)
{
    int ignored = 0;

    if (apply_redirections(cmd) < 0)
        _exit(1);
    if (cmd->argc == 0)
        _exit(0);
    if (is_builtin(cmd)) {              /* built-in used in a pipe or with & */
        int status = run_builtin(cmd, &ignored);
        fflush(stdout);
        _exit(status);
    }
    execvp(cmd->argv[0], cmd->argv);    /* searches PATH if there is no '/' */

    /* We only get here if exec failed. */
    int error = errno;
    if (error == ENOENT && strchr(cmd->argv[0], '/') == NULL)
        fprintf(stderr, "minishell: %s: command not found\n", cmd->argv[0]);
    else
        fprintf(stderr, "minishell: %s: %s\n", cmd->argv[0], strerror(error));
    _exit(error == ENOENT ? 127 : 126);
}

/* fork a child; in_fd/out_fd are pipe ends (or -1 if not used). */
static pid_t spawn(const struct command *cmd, int in_fd, int out_fd,
                   int unused_fd, int background)
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("minishell: fork");
        return -1;
    }
    if (pid == 0) {
        /* Ctrl-C should stop foreground programs, not background ones. */
        signal(SIGINT, background ? SIG_IGN : SIG_DFL);
        if (unused_fd >= 0)
            close(unused_fd);
        if (in_fd >= 0) {
            dup2(in_fd, STDIN_FILENO);
            close(in_fd);
        }
        if (out_fd >= 0) {
            dup2(out_fd, STDOUT_FILENO);
            close(out_fd);
        }
        run_child(cmd);     /* file redirections override the pipe */
    }
    return pid;
}

/* Wait for one child and convert its result to an exit status. */
static int wait_for(pid_t pid)
{
    int status;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR)
            return 1;
    }
    if (WIFSIGNALED(status)) {
        if (WTERMSIG(status) == SIGINT)
            putchar('\n');
        return 128 + WTERMSIG(status);
    }
    return WEXITSTATUS(status);
}

/* A built-in runs in the shell, so save stdin/stdout and restore them. */
static void run_builtin_in_shell(const struct command *cmd, int *should_exit)
{
    fflush(stdout);
    int saved_in = fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 10);
    int saved_out = fcntl(STDOUT_FILENO, F_DUPFD_CLOEXEC, 10);

    if (apply_redirections(cmd) < 0)
        last_status = 1;
    else
        last_status = run_builtin(cmd, should_exit);

    fflush(stdout);
    if (saved_in >= 0) {
        dup2(saved_in, STDIN_FILENO);
        close(saved_in);
    }
    if (saved_out >= 0) {
        dup2(saved_out, STDOUT_FILENO);
        close(saved_out);
    }
}

/* cmd1 | cmd2 */
static void run_pipeline(const struct line *line)
{
    int fd[2];

    if (pipe(fd) < 0) {
        perror("minishell: pipe");
        last_status = 1;
        return;
    }
    pid_t left = spawn(line->first, -1, fd[1], fd[0], line->background);
    pid_t right = spawn(line->second, fd[0], -1, fd[1], line->background);

    /* The parent must close both ends, or cmd2 never sees end-of-file. */
    close(fd[0]);
    close(fd[1]);

    if (line->background) {
        if (right > 0)
            printf("[background pid %d]\n", (int)right);
        last_status = 0;
        return;
    }
    if (left > 0)
        wait_for(left);
    last_status = right > 0 ? wait_for(right) : 1;
}

void execute_line(const struct line *line, int *should_exit)
{
    if (line->name != NULL) {                       /* NAME=value */
        setenv(line->name, line->value ? line->value : "", 1);
        last_status = 0;
        return;
    }

    fflush(stdout);         /* so children do not repeat buffered text */

    if (line->second != NULL) {
        run_pipeline(line);
        return;
    }
    if (is_builtin(line->first) && !line->background) {
        run_builtin_in_shell(line->first, should_exit);
        return;
    }

    pid_t pid = spawn(line->first, -1, -1, -1, line->background);
    if (pid < 0) {
        last_status = 1;
    } else if (line->background) {
        printf("[background pid %d]\n", (int)pid);
        last_status = 0;
    } else {
        last_status = wait_for(pid);
    }
}
