# Simple C AoC Makefile
# Builds build/dayXX from dayXX.c

BUILD_PATH := build

# TOOLCHAIN  #
CC   := gcc
GDB  := gdb
SIZE := size

CFLAGS += -O2 -std=gnu99 -g -Wall -Wextra -Wformat=2 -Wno-format-zero-length -Wformat-signedness
CFLAGS += -fsanitize=address,undefined
CFLAGS += $(EXTRA_FLAGS)

# Every dayXX.c in the repo root becomes a build/dayXX executable.
DAYS := $(patsubst %.c,%,$(wildcard day*.c))
BINS := $(addprefix $(BUILD_PATH)/,$(DAYS))

.PHONY: all help clean

all: $(BINS) ## Build every day.

$(BUILD_PATH)/%: %.c aoc.h ## Build a single day solution, e.g. `make build/dayXX`.
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

# `make dayXX` is shorthand for `make build/dayXX`.
# The no-op recipe stops make from falling through to its built-in `%: %.c` rule.
.PHONY: $(DAYS)
$(DAYS): %: $(BUILD_PATH)/% ## alias to build a day solution, e.g. `make dayXX`.
	@# alias for build/%

help: ## List available targets.
	@grep -hE '^[^[:space:]#][^:=]*:.*## ' $(MAKEFILE_LIST) \
		| sed 's|\$$(BUILD_PATH)|$(BUILD_PATH)|g' \
		| awk 'BEGIN {FS = ":.*## "}; {printf "  %-18s %s\n", $$1, $$2}'

clean: ## Delete built executables.
	@echo "Deleting executables and directories..."
	rm -rf $(BUILD_PATH)
