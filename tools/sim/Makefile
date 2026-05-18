# tools/sim/Makefile
CC ?= gcc
CFLAGS ?= -O2 -g -Wall -Wextra -Wno-unused-parameter -DALTNET_HOST=1
INC := -I../../include

SRC := altnet_sim.c \
       ../../src/util/frame.c \
       ../../src/util/crc.c \
       ../../src/util/dedup.c \
       ../../src/util/log.c \
       ../../src/security/aes_ccm.c \
       ../../src/security/replay.c \
       ../../src/security/ids.c \
       ../../src/net/routing.c \
       ../../src/net/altnet_core.c \
       ../../src/mac/mac.c \
       ../../src/hal/host/hal_host.c \
       ../../src/hal/host/virtual_radio.c

altnet_sim: $(SRC)
	$(CC) $(CFLAGS) $(INC) -o $@ $^ -lm

run: altnet_sim
	./altnet_sim

clean:
	rm -f altnet_sim

.PHONY: run clean
