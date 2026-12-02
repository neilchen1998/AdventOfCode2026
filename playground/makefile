CXX = clang++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -fsanitize=address,undefined

# fmt
FMT_PREFIX = $(shell brew --prefix fmt)
FMT_FLAGS = -I$(FMT_PREFIX)/include -L$(FMT_PREFIX)/lib -lfmt

target ?=
BUILD_DIR = playground/build/$(target)
APP = $(BUILD_DIR)/app

.PHONY: build run clean

build:
ifeq ($(strip $(target)),)
	$(error Usage: make -f playground/makefile build target=<dir>)
endif
	@mkdir -p $(BUILD_DIR)
	@$(CXX) $(CXXFLAGS) $(FMT_FLAGS) $(target)/code/main.cc -o $(APP)

run: build
	./$(APP)

clean:
	rm -rf playground/build
