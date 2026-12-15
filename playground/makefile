CXX = clang++
AR = ar
CXXFLAGS = -std=c++23 -O2 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -Wno-dollar-in-identifier-extension -I.

# CaDiCaL
CADICAL_PREFIX = $(shell brew --prefix cadical)
CADICAL_FLAGS = -I$(CADICAL_PREFIX)/include -L$(CADICAL_PREFIX)/lib  -lcadical

# dlib
DLIB_PREFIX = $(shell brew --prefix dlib)
DLIB_FLAGS = -I$(DLIB_PREFIX)/include -L$(DLIB_PREFIX)/lib  -ldlib

# Eigen
EIGEN_PREFIX = $(shell brew --prefix eigen)
EIGEN_FLAGS = -I$(EIGEN_PREFIX)/include/eigen3

# fmt
FMT_PREFIX = $(shell brew --prefix fmt)
FMT_FLAGS = -I$(FMT_PREFIX)/include -L$(FMT_PREFIX)/lib -lfmt

# common
COMMON_SRCS = $(wildcard common/*.cc common/*/*.cc)
COMMON_OBJS = $(patsubst common/%.cc,playground/build/common/%.o,$(COMMON_SRCS))
COMMON_LIB  = playground/build/libcommon.a

target ?=
BUILD_DIR = playground/build/$(target)
APP = $(BUILD_DIR)/app

.PHONY: build run clean

$(COMMON_LIB): $(COMMON_OBJS)
	@mkdir -p $(dir $@)
	@$(AR) rcs $@ $^

playground/build/common/%.o: common/%.cc
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(FMT_FLAGS) $(EIGEN_FLAGS) -c $< -o $@

TARGET_SRCS = $(wildcard $(target)/code/*.cc)

build: $(COMMON_LIB)
ifeq ($(strip $(target)),)
	$(error Usage: make -f playground/makefile build target=<dir>)
endif
	@mkdir -p $(BUILD_DIR)
	@$(CXX) $(CXXFLAGS) $(CADICAL_FLAGS) $(DLIB_FLAGS) $(EIGEN_FLAGS) $(FMT_FLAGS) $(TARGET_SRCS) $(COMMON_LIB) -o $(APP)

run: build
	./$(APP)

clean:
	rm -rf playground/build
