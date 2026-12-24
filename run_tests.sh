#!/bin/bash
# Runs test cases in minishell and prints each command with its output.
SHELL_BIN="$PWD/minishell"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 1

# run "title" "line1" "line2" ...   (all lines go to one minishell session)
run() {
    echo "===== $1 ====="
    shift
    for line in "$@"; do echo "minishell> $line"; done
    echo "--- output ---"
    printf '%s\n' "$@" | "$SHELL_BIN" 2>&1
    echo "--- shell exit status: $? ---"
    echo
}

run "Empty lines and comments" "" "    " "# a comment" "echo still running"
run "Command with arguments" "echo one two three" "ls -d /tmp"
run "Command not found" "nosuchcommand" 'echo status=$?'
run "cd and pwd" "cd /tmp" "pwd" "cd /no/such/dir" "cd" "pwd"
run "Environment variables" 'echo $USER_NOT_SET end' "NAME=world" 'echo hello-$NAME' 'echo ${NAME}'
run "Output and append" "echo first > out.txt" "echo second >> out.txt" "cat out.txt"
run "Input redirection" "echo banana > f.txt" "echo apple >> f.txt" "sort < f.txt > sorted.txt" "cat sorted.txt"
run "Built-in with redirection" "pwd > where.txt" "cat where.txt" "echo screen again"
run "Pipeline" "ls / | head -n 3" "echo abc | tr a-z A-Z"
run "Bad redirection file" "cat < missing.txt" "echo recovered"
run "Syntax errors" "ls |" "| ls" "echo >" "a | b | c" "echo recovered"
run "Background" "sleep 1 &" "echo not waiting"
run "exit with a status" "exit 3" "echo this is not printed"
