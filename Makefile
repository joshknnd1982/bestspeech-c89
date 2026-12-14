# BeSTspeech C89 library
CC      ?= cc
CFLAGS  ?= -std=c89 -pedantic -Wall -Wextra -O2
AR      ?= ar

SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))

all: build/libbst.a build/bstrun build/say2wav

build/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/libbst.a: $(OBJ)
	rm -f $@
	$(AR) rcs $@ $(OBJ)

build/bstrun: tests/bstrun.c build/libbst.a
	$(CC) $(CFLAGS) -Isrc -o $@ $< build/libbst.a

build/say2wav: examples/say2wav.c build/libbst.a
	$(CC) $(CFLAGS) -Isrc -o $@ $< build/libbst.a

check: build/bstrun build/marks
	sh tests/run_tests.sh
	build/marks tests/marks_corpus.txt

build/marks: tests/marks.c build/libbst.a
	$(CC) $(CFLAGS) -Isrc -o $@ $< build/libbst.a

# NVDA add-on: driver tests against stand-in NVDA modules (needs python3)
check-nvda:
	CC="$(CC)" sh nvda/test/run.sh

# same, plus all scripts at once on separate threads (needs POSIX threads)
build/bstrun_mt: tests/bstrun.c build/libbst.a
	$(CC) $(CFLAGS) -DBSTRUN_THREADS -pthread -Isrc -o $@ $< build/libbst.a

check-threads: build/bstrun_mt
	sh tests/run_tests.sh build/bstrun_mt

clean:
	rm -rf build nvda/test/build

.PHONY: all check check-threads check-nvda clean
