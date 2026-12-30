CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic

.PHONY: all test clean

all: minishell

minishell: src/main.c
	$(CC) $(CFLAGS) $< -o $@

test: minishell
	sh tests/smoke.sh "$(CURDIR)/minishell"

clean:
	rm -f minishell
