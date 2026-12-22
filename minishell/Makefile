
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pthread

PROGRAM = minishell

OBJECTS = main.o parser.o executor.o history.o jobs.o scheduler.o

.PHONY: all run clean

all: $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(PROGRAM) $(OBJECTS)

%.o: %.c shell.h
	$(CC) $(CFLAGS) -c $<

run: $(PROGRAM)
	./$(PROGRAM)

clean:
	rm -f $(OBJECTS) $(PROGRAM)

