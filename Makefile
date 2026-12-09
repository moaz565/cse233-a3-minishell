# Makefile bta3 CSE233 Assignment 3 - minishell
# Ektb "make" 3shan y3ml build ll executable ./minishell

CC      ?= cc
FLEX    ?= flex
BISON   ?= bison
CFLAGS  ?= -Wall -Wextra -O2 -g -std=gnu99
LDFLAGS ?=

TARGET  = minishell
OBJS    = shell.lex.o shell.tab.o command.o parser.o executor.o builtins.o main.o
HEADERS = shell.h

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

# Bison bytl3 el parser w el header bta3 el tokens
shell.tab.c shell.tab.h: shell.y $(HEADERS)
	$(BISON) -d -o shell.tab.c shell.y

# Flex bytl3 el scanner w by3ml include l shell.tab.h
shell.lex.c: shell.l shell.tab.h
	$(FLEX) -o shell.lex.c shell.l

shell.tab.o: shell.tab.c
	$(CC) $(CFLAGS) -Wno-unused-parameter -c -o $@ shell.tab.c

shell.lex.o: shell.lex.c shell.tab.h
	$(CC) $(CFLAGS) -Wno-unused-function -c -o $@ shell.lex.c

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) shell.tab.c shell.tab.h shell.lex.c $(TARGET)
