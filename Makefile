CC      := gcc
CFLAGS  := -std=c23 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -O2 -Iinclude
LDFLAGS := -lsqlite3
SRC     := $(wildcard src/*.c)

cfetch: $(SRC) logo.txt
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@

run: cfetch
	./cfetch

install: cfetch
	install -Dm755 cfetch /usr/local/bin/cfetch

clean:
	rm -f cfetch