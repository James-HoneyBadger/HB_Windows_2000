CC ?= cc
CFLAGS ?= -O2 -std=c89 -Wall -Wextra -pedantic
.PHONY: all clean
all: build/sunrise2000
build/sunrise2000: reader.c reader.h main.c
	mkdir -p build
	$(CC) $(CFLAGS) reader.c main.c -o $@
clean:
	rm -rf build
