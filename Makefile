CC      := gcc
CFLAGS  := -Wall -Wextra

PROG    := main
SOURCES := main.c
OBJECTS := $(SOURCES:%.c=%.o)

$(PROG): $(OBJECTS)
	$(CC) -o $@ $^

$(OBJECTS): %.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

