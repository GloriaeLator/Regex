TARGET   := regex
SRC_DIR  := src
INC_DIR  := include
TEST_DIR := test

CC       := gcc
CPPFLAGS := -I$(INC_DIR) -MMD -MP
WARN     := -Wall -Wextra -Wpedantic -Wshadow
CFLAGS   := -std=c11 $(WARN) -O2 -g
LDFLAGS  :=
LDLIBS   :=

ifeq ($(DEBUG),1)
BUILD   := build/debug
CFLAGS  := -std=c11 $(WARN) -O0 -g3 -fno-omit-frame-pointer \
           -fsanitize=address,undefined
LDFLAGS += -fsanitize=address,undefined
else
BUILD   := build/release
endif

# every src/*.c is part of the engine except main.c, which only the CLI uses;
# the benchmark driver links the same engine objects, so a new source file
# is picked up by both without editing a list anywhere
SRCS        := $(wildcard $(SRC_DIR)/*.c)
OBJS        := $(SRCS:$(SRC_DIR)/%.c=$(BUILD)/%.o)
ENGINE_OBJS := $(filter-out $(BUILD)/main.o,$(OBJS))
BIN         := $(BUILD)/$(TARGET)

BENCH_SRC := $(TEST_DIR)/bench_lines.c
BENCH_OBJ := $(BUILD)/bench_lines.o
BENCH_BIN := $(BUILD)/bench_lines

DEPS := $(OBJS:.o=.d) $(BENCH_OBJ:.o=.d)

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.PHONY: all debug run strict test bench bench-bin clean help

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BENCH_BIN): $(BENCH_OBJ) $(ENGINE_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BENCH_OBJ): $(BENCH_SRC) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

debug:
	$(MAKE) DEBUG=1

run: all
	./$(BIN) $(ARGS)

strict:
	@for f in $(SRCS) $(BENCH_SRC); do \
	    $(CC) -I$(INC_DIR) -std=c11 $(WARN) -Wconversion -Wsign-conversion \
	        -fsyntax-only $$f; \
	done

# every error message: make test  (sanitizer build: make test DEBUG=1)
test: all
	$(TEST_DIR)/errors.sh $(BIN)

bench-bin: $(BENCH_BIN)

# make bench BENCH_ARGS='5000000 5'   (lines, runs)
bench: $(BENCH_BIN)
	BENCH_BIN=$(BENCH_BIN) $(TEST_DIR)/bench.sh $(BENCH_ARGS)

clean:
	rm -rf build

help:
	@echo 'make                 release build -> build/release/$(TARGET)'
	@echo 'make debug           sanitizer build -> build/debug/$(TARGET)'
	@echo 'make run ARGS=...    build, then run with ARGS'
	@echo 'make test            check every error message (DEBUG=1: under sanitizers)'
	@echo "make bench           time against grep/rg; BENCH_ARGS='lines runs'"
	@echo 'make strict          syntax-only pass with -Wconversion -Wsign-conversion'
	@echo 'make clean           remove build/'

-include $(DEPS)
