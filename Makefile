CC       := gcc
AR       := ar

CFLAGS   := -Wall -Wextra -Wpedantic -std=c11 -O2
CPPFLAGS := -D_POSIX_C_SOURCE=200112L -Iinclude
DEPFLAGS := -MMD -MP

ARFLAGS  := rcs

BUILD    := build
OBJ_DIR  := $(BUILD)/obj
LIB_DIR  := $(BUILD)/lib
TEST_DIR := $(BUILD)/tests

LIB      := $(LIB_DIR)/libtantalum.a

LIB_SRC  := $(wildcard src/*.c)
LIB_OBJ  := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(LIB_SRC))
LIB_DEP  := $(LIB_OBJ:.o=.d)

TEST_POLL_SRC    := tests/test_poll.c
TEST_POLL_TARGET := $(TEST_DIR)/test_poll

TEST_SRC := $(wildcard tests/test_*.c)
TEST_BIN := $(sort $(patsubst tests/%.c,$(TEST_DIR)/%,$(TEST_SRC)) $(TEST_POLL_TARGET))
TEST_DEP := $(TEST_BIN:=.d)

TEST_TARGETS := $(TEST_BIN)

.DEFAULT_GOAL := all

.PHONY: all library tests test clean rebuild

all: $(LIB) $(TEST_TARGETS)

library: $(LIB)

tests: $(TEST_TARGETS)

$(OBJ_DIR) $(LIB_DIR) $(TEST_DIR):
	@mkdir -p $@

$(OBJ_DIR)/%.o: src/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(LIB): $(LIB_OBJ) | $(LIB_DIR)
	$(AR) $(ARFLAGS) $@ $^

$(TEST_POLL_TARGET): $(TEST_POLL_SRC) $(LIB) | $(TEST_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -MF $@.d $< -L$(LIB_DIR) -ltantalum -o $@

$(TEST_DIR)/%: tests/%.c $(LIB) | $(TEST_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -MF $@.d $< -L$(LIB_DIR) -ltantalum -o $@

test: all
	@echo "========================================"
	@echo "Running Tantalum Test Suite..."
	@echo "========================================"
	@set -e; \
	for test in $(TEST_TARGETS); do \
		echo ""; \
		echo "Running $$(basename "$$test")..."; \
		"$$test"; \
	done; \
	echo ""; \
	echo "========================================"; \
	echo "All Tantalum tests passed successfully!"; \
	echo "========================================"

clean:
	rm -rf $(BUILD)

rebuild: clean all

-include $(LIB_DEP) $(TEST_DEP)