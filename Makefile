.PHONY: all clean distclean

CC = gcc
CFLAGS = -g -Wall -Wextra -std=c17 #-fsanitize=address

EXEC = test
MODULES = bytes nstring shell-interaction parray util process run-program sigchld job-update

all: bin/$(EXEC) bin/readline-version-at-least

obj:
	mkdir obj

bin:
	mkdir bin

obj/%.o : src/%.c | obj
	$(CC) -c $(CFLAGS) -I include $< -o $@

bin/$(EXEC): obj/$(EXEC).o $(addprefix obj/,$(MODULES:=.o)) | bin
	$(CC) $(CFLAGS) -o $@ $^

bin/readline-version-at-least: src/readline-version-at-least.c |
	$(CC) $(CFLAGS) -o $@ $^ -lreadline

clean:
	rm -rf obj

distclean: clean
	rm -rf bin
	rm -rf readline-*
	rm -rf bash-*
