CC     = gcc
CFLAGS = -Wall -Wextra -g -D_GNU_SOURCE
OBJS   = main.o command.o builtins.o executor.o parser.tab.o lex.yy.o

all: minishell

minishell: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Bison creates parser.tab.c and parser.tab.h
parser.tab.c parser.tab.h: shell.y command.h
	bison -d -o parser.tab.c shell.y

# Flex creates lex.yy.c
lex.yy.c: shell.l parser.tab.h command.h
	flex -o lex.yy.c shell.l

main.o: main.c command.h executor.h parser.tab.h
command.o: command.c command.h
builtins.o: builtins.c builtins.h command.h
executor.o: executor.c executor.h builtins.h command.h
parser.tab.o: parser.tab.c command.h
lex.yy.o: lex.yy.c parser.tab.h command.h

test: minishell
	bash run_tests.sh | tee test_log.txt

clean:
	rm -f minishell *.o parser.tab.c parser.tab.h lex.yy.c test_log.txt

.PHONY: all test clean
