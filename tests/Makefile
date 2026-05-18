# tests/Makefile — host unit tests
CC      ?= gcc
CFLAGS  ?= -O2 -g -Wall -Wextra -Wno-unused-parameter -DALTNET_HOST=1
INCDIR  := -I../include

SRC := \
  ../src/util/frame.c \
  ../src/util/crc.c \
  ../src/util/dedup.c \
  ../src/util/log.c \
  ../src/security/aes_ccm.c \
  ../src/security/replay.c \
  ../src/security/ids.c \
  ../src/net/routing.c \
  ../src/hal/host/hal_host.c

all: run

test_main: test_main.c $(SRC)
	$(CC) $(CFLAGS) $(INCDIR) -o $@ $^ -lm

run: test_main
	./test_main

clean:
	rm -f test_main

.PHONY: all run clean
