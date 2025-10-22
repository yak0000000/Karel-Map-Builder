# variables
CC=gcc
CFLAGS=-std=c11
LDLIBS=-lm
OUTPUT=$@

# targets
%: %.c
	$(CC) $(CFLAGS) $@.c $(LDLIBS) -o $(OUTPUT)


