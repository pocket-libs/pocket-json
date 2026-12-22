CC      ?= cc
CXX     ?= c++
CFLAGS  ?= -O2 -g -std=c99 -Wall -Wextra
SAN      = -fsanitize=address,undefined -fno-omit-frame-pointer
ITERS   ?= 1000000
BUILD    = build

.PHONY: all tables test test-portable bench clean

all: test

# the generated tables in the header (pow10 & pow5): generated again
tables:
	python3 tools/gen_tables.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/api: tests/api.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/numbers: tests/numbers.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@ -lm
$(BUILD)/numbers-portable: tests/numbers.c pocketjson.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) -DPJ_PORTABLE $< -o $@ -lm
$(BUILD)/cxx: tests/api.c pocketjson.h | $(BUILD)
	$(CXX) -O1 -x c++ -std=c++11 -Wall $< -o $@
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
