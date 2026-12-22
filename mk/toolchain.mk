# lumesql - A minimal SQL database engine in modern C++
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

CXX    ?= c++
AR     := ar
PYTHON := python3

# Prefer clang-format on PATH, else Homebrew's LLVM.
CLANG_FORMAT ?= $(or $(shell command -v clang-format 2>/dev/null), \
                     $(wildcard /opt/homebrew/opt/llvm/bin/clang-format), clang-format)

# GoogleTest, for the tests only: Homebrew's prefix, else the system paths.
GTEST_PREFIX ?= $(patsubst %/include/gtest/gtest.h,%,$(firstword \
                  $(wildcard /opt/homebrew/opt/googletest/include/gtest/gtest.h \
                             /usr/local/opt/googletest/include/gtest/gtest.h)))
GTEST_CXXFLAGS := $(if $(GTEST_PREFIX),-isystem $(GTEST_PREFIX)/include)
GTEST_LDLIBS   := $(if $(GTEST_PREFIX),-L$(GTEST_PREFIX)/lib) -lgtest -lgtest_main -pthread

OS := $(shell uname -s | tr A-Z a-z)

CXXFLAGS_WARN := -Wall -Wextra -Wpedantic -Werror
CXXFLAGS_WARN += -Wshadow
CXXFLAGS_WARN += -Wconversion
CXXFLAGS_WARN += -Wold-style-cast
CXXFLAGS_WARN += -Wnon-virtual-dtor
CXXFLAGS_WARN += -Woverloaded-virtual
CXXFLAGS_WARN += -Wimplicit-fallthrough
CXXFLAGS_WARN += -Wnull-dereference

ifeq ($(DEBUG),1)
    CXXFLAGS_OPT := -O0 -g3
    CXXFLAGS_SAN := -fsanitize=$(SAN) -fno-omit-frame-pointer
    ifneq ($(findstring undefined,$(SAN)),)
        CXXFLAGS_SAN += -fno-sanitize-recover=undefined
    endif
else
    CXXFLAGS_OPT := -O2 -DNDEBUG
endif

CXXFLAGS_INC := -I include -I src

CXXFLAGS := -std=c++23 $(CXXFLAGS_WARN) $(CXXFLAGS_OPT) $(CXXFLAGS_SAN) $(CXXFLAGS_INC)
LDFLAGS  := $(CXXFLAGS_SAN)
ARFLAGS  := rcs
