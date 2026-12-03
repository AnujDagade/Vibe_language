CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11
SRCS = main.c lexer.c ast.c parser.c codegen.c
OBJS = $(SRCS:.c=.o)
TARGET = vibec-boot

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
