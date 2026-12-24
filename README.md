# minishell (CSE233 Assignment 3)

## Build and run (Linux or GitHub Codespaces)

    sudo apt-get update && sudo apt-get install -y flex bison
    make
    ./minishell

Run the test cases (also saved to `test_log.txt`):

    make test

Leave the shell with `exit` or Ctrl-D.

## Files

| File | Purpose |
|------|---------|
| `shell.l` | Flex scanner (tokens) |
| `shell.y` | Bison grammar, builds `struct line` |
| `command.c/.h` | Command structures and `$VAR` expansion |
| `executor.c/.h` | fork, execvp, redirection, pipe, wait |
| `builtins.c/.h` | cd, pwd, exit |
| `main.c` | Prompt and read loop |

## Features

- External commands found through `PATH`, with arguments
- Built-ins: `cd dir`, `pwd`, `exit [n]`
- `<`, `>`, `>>`, and one pipe `cmd1 | cmd2`
- `$VAR` expansion and `NAME=value`
- Error messages and recovery from syntax errors
- The prompt appears only when input is a terminal

## Extra features

- Background jobs with `&`
- `${VAR}` and `$?`
- `#` comments

## Known limitations

- No quoting or escaping: quotes are passed to the program as typed
- Only one pipe per line
- No wildcards (`*`), `;`, `&&`, `||` or `2>`
- `NAME=value` must be alone on its line; it sets an environment variable
- `cd` with no directory prints an error (it does not go to HOME)
- An expanded variable is not split into several words
- No job control (`jobs`, `fg`, `bg`)
