CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2

SRC = src/voyage/voyage.c
TEST = tests/test_main.c

test: $(TEST) $(SRC)
	$(CC) $(CFLAGS) -o tests/test_main $(TEST) $(SRC)
	./tests/test_main

clean:
	rm -f tests/test_main

.PHONY: test clean
