CC      ?= cc
CFLAGS  ?= -O2 -g -std=c99 -Wall -Wextra
SAN      = -fsanitize=address,undefined -fno-omit-frame-pointer
ITERS   ?= 1000000
BUILD    = build

.PHONY: all header test test-portable bench clean

all: test

# pocketjson.h is made from pocketjson.h.in & the generated tables
header: pocketjson.h
pocketjson.h: pocketjson.h.in tools/build.py tools/gen_pow10.py tools/gen_pow5.py
	python3 tools/build.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/api: tests/api.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/numbers: tests/numbers.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@ -lm
$(BUILD)/numbers-portable: tests/numbers.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) -DPJ_PORTABLE $< -o $@ -lm
$(BUILD)/cxx: tests/api.c pocketjson.h | $(BUILD)
	c++ -O1 -x c++ -std=c++11 -Wall $< -o $@
$(BUILD)/bench: tests/bench.c pocketjson.h | $(BUILD)
	$(CC) -O3 -std=c99 $< -o $@

test: $(BUILD)/api $(BUILD)/numbers $(BUILD)/cxx
	$(BUILD)/api
	$(BUILD)/cxx
	$(BUILD)/numbers $(ITERS)

test-portable: $(BUILD)/numbers-portable
	$(BUILD)/numbers-portable 200000

# bench FILES="a.json b.json"  (or: python3 tools/gen_bench.py <dir>, for some)
bench: $(BUILD)/bench
	$(BUILD)/bench $(FILES)

clean:
	rm -rf $(BUILD)
