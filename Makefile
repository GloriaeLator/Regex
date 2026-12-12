TARGET  := regex
SRC_DIR := src
INC_DIR := include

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

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD)/%.o)
DEPS := $(OBJS:.o=.d)
BIN  := $(BUILD)/$(TARGET)

.PHONY: all debug run strict test bench clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

debug:
	$(MAKE) DEBUG=1

run: all
	./$(BIN) $(ARGS)

strict:
	@for f in $(SRCS); do \
	    $(CC) -I$(INC_DIR) -std=c11 $(WARN) -Wconversion -Wsign-conversion \
	        -fsyntax-only $$f; \
	done

# every error message: make test  (sanitizer build: make test DEBUG=1)
test: all
	test/errors.sh $(BIN)

# make bench BENCH_ARGS='5000000 5'   (lines, runs)
bench:
	test/bench.sh $(BENCH_ARGS)

clean:
	rm -rf build

-include $(DEPS)
