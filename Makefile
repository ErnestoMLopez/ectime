NAME       := ectime
ARCH       ?= x86
BUILD_PATH ?= build
OBJ_PATH   ?= $(BUILD_PATH)/obj/$(ARCH)
LIB_PATH   ?= $(BUILD_PATH)/lib/$(ARCH)
DOC_PATH   := doc

CC ?= gcc
AR ?= ar
CFLAGS ?= -Wall -Wextra -Wpedantic -g
ECT_CFLAGS := -std=c99
override CPPFLAGS += -Iinclude

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=$(OBJ_PATH)/%.o)
LIB  := $(LIB_PATH)/lib$(NAME).a

.PHONY: all lib test doc coverage clean

all:
	$(MAKE) lib
	$(MAKE) test
	$(MAKE) coverage
	$(MAKE) doc

lib: $(LIB)

$(LIB): $(OBJS)
	@mkdir -p $(@D)
	$(AR) rcs $@ $^

$(OBJ_PATH)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(ECT_CFLAGS) -MMD -MP -c $< -o $@

test:
	cmake -S . -B $(BUILD_PATH)/test -DENABLE_TESTS=ON -DENABLE_SANITIZERS=ON -DENABLE_COVERAGE=OFF -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_PATH)/test
	ctest --test-dir $(BUILD_PATH)/test --output-on-failure

coverage:
	cmake -S . -B $(BUILD_PATH)/coverage -DENABLE_TESTS=ON -DENABLE_SANITIZERS=OFF -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_PATH)/coverage
	find $(BUILD_PATH)/coverage -name '*.gcda' -delete
	ctest --test-dir $(BUILD_PATH)/coverage --output-on-failure
	cmake --build $(BUILD_PATH)/coverage --target coverage-report

doc:
	doxygen Doxyfile

clean:
	rm -rf $(BUILD_PATH)
	rm -rf $(DOC_PATH)

-include $(OBJS:.o=.d)
