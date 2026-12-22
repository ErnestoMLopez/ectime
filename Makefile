NAME    = ectime
PREFIX  ?=
CC      = $(PREFIX)gcc
AR      = $(PREFIX)ar
BUILD   := build
DOC     := doc
CFLAGS  += -std=c99 -Wall -Wextra -Wpedantic -g
override CPPFLAGS += -Iinclude

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

.PHONY: all lib test doc coverage clean

all:
	$(MAKE) lib
	$(MAKE) test
	$(MAKE) coverage
	$(MAKE) doc

lib: $(BUILD)/lib$(NAME).a

$(BUILD)/lib$(NAME).a: $(OBJS)
	$(AR) rcs $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

test:
	cmake -S . -B $(BUILD)/test -DENABLE_TESTS=ON -DENABLE_SANITIZERS=ON -DENABLE_COVERAGE=OFF -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD)/test
	ctest --test-dir $(BUILD)/test --output-on-failure

coverage:
	cmake -S . -B $(BUILD)/coverage -DENABLE_TESTS=ON -DENABLE_SANITIZERS=OFF -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD)/coverage
	find $(BUILD)/coverage -name '*.gcda' -delete
	ctest --test-dir $(BUILD)/coverage --output-on-failure
	cmake --build $(BUILD)/coverage --target coverage-report

doc:
	doxygen Doxyfile

clean:
	rm -rf $(BUILD)
	rm -rf $(DOC)

-include $(OBJS:.o=.d)
