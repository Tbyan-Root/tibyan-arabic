CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2
SRC := src/utf8.c src/arabic_tables.c src/normalize.c src/diacritics.c \
       src/tokenize.c src/shaping.c src/compare.c src/detect.c
OBJ := $(SRC:.c=.o)

all: libtibyan_arabic.a

libtibyan_arabic.a: $(OBJ)
	ar rcs $@ $(OBJ)

src/%.o: src/%.c src/tibyan_arabic.h src/internal.h
	$(CC) $(CFLAGS) -c $< -o $@

test: tests/test_arabic
	./tests/test_arabic

tests/test_arabic: tests/test_arabic.c $(SRC) src/tibyan_arabic.h src/internal.h
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined \
	    tests/test_arabic.c $(SRC) -o $@

bench: bench/benchmark
	./bench/benchmark

bench/benchmark: bench/benchmark.c $(SRC) src/tibyan_arabic.h src/internal.h
	$(CC) $(CFLAGS) -O3 bench/benchmark.c $(SRC) -o $@

clean:
	rm -f $(OBJ) libtibyan_arabic.a tests/test_arabic bench/benchmark

.PHONY: all test bench clean
