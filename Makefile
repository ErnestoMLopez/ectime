NAME    = ectime
PREFIX  ?=
CC      = $(PREFIX)gcc
AR      = $(PREFIX)ar
BUILD   := build
DOC     := doc
CFLAGS  += -std=c99 -Wall -Wextra -Wpedantic -g -Iinclude

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

.PHONY: all lib run test coverage clean

all: lib test doc

lib: $(BUILD)/lib$(NAME).a

$(BUILD)/lib$(NAME).a: $(OBJS)
	$(AR) rcs $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: $(BUILD)/$(NAME)_main
	./$(BUILD)/$(NAME)_main

$(BUILD)/$(NAME)_main: src/main.c $(OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $< $(OBJS) -o $@

test: lib
	cmake -S . -B $(BUILD)/test -DENABLE_TESTS=ON -DENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD)/test
	ctest --test-dir $(BUILD)/test --output-on-failure

doc:
	doxygen Doxyfile

coverage:
	cmake -S . -B $(BUILD)/test -DENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
	$(MAKE) -C $(BUILD)/test coverage

clean:
	rm -rf $(BUILD)
	rm -rf $(DOC)

-include $(OBJS:.o=.d)
