CC=gcc
CFLAGS=-Wall -Wextra -O2 -std=c11
BIN=loogal
LDLIBS=-lm -lwebp -ltiff


SRC=src/main.c \
	src/loogal_cli.c \
	src/loogal_paths.c \
	src/loogal_scan.c \
	src/loogal_image_types.c \
	src/loogal_image_decode.c \
	src/loogal_lnv1_signature.c \
	src/loogal_signature_store.c \
	src/loogal_signature_distance.c \
	src/loogal_search.c \
	src/loogal_results.c \
	src/loogal_records.c \
	src/loogal_places.c \
	src/loogal_learn.c \
	src/loogal_logs.c \
	src/loogal_utils.c

all: $(BIN)

$(BIN): $(SRC) include/loogal.h
	$(CC) $(CFLAGS) -o $(BIN) $(SRC) $(LDLIBS)

test: all
	sh tests/smoke.sh

clean:
	rm -f $(BIN)

.PHONY: all test clean
