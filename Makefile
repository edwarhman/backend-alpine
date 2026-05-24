# backend-tablet Makefile
# Builds a static binary for Alpine Linux (ARMv7 target)
#
# For native compilation on the tablet:
#   make
#
# For cross-compilation from x86_64:
#   CC=armv7-alpine-linux-musl-gcc make

CC ?= gcc
CFLAGS ?= -Os -Wall -Wextra -std=c99
LDFLAGS ?= -static -s
SRC = src/main.c src/server.c src/handlers.c src/json.c src/storage.c
OBJ = $(SRC:.c=.o)
TARGET = server

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ -lm

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	./$(TARGET)
