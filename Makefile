TARGET  := regex
SRC_DIR := src
BUILD   := build

CC ?= gcc
CPPFLAGS := -Iinclude -MMD -MP
CFLAGS   := -Wall -Wextra -O2 -g
LDFLAGS  :=
LDLIBS   :=

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean run debug

all: $(BUILD)/$(TARGET)

$(BUILD)/$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

debug: CFLAGS := -std=c11 -Wall -Wextra -O0 -g3 -fsanitize=address,undefined
debug: LDFLAGS += -fsanitize=address,undefined
debug: clean all

run: all
	./$(BUILD)/$(TARGET)

clean:
	rm -rf $(BUILD)

-include $(DEPS)
