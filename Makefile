CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2

SRC = src/voyage/voyage.c src/voyage/fm1/panel_bind.c src/voyage/fm1/screen_bind.c src/voyage/fm1/audio_bind.c
TEST = tests/test_main.c

test: $(TEST) $(SRC) web-preview/sim_host.c
	$(CC) $(CFLAGS) -DFM1_HOST_TEST -o tests/test_main $(TEST) $(SRC) web-preview/sim_host.c
	./tests/test_main

clean:
	rm -f tests/test_main

.PHONY: test clean
