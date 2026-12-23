# lumesql - A minimal SQL database engine in C
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

CC     ?= cc
AR     := ar
PYTHON := python3

# Prefer clang-format on PATH, else Homebrew's LLVM.
CLANG_FORMAT ?= $(or $(shell command -v clang-format 2>/dev/null), \
                     $(wildcard /opt/homebrew/opt/llvm/bin/clang-format), clang-format)

OS := $(shell uname -s | tr A-Z a-z)

CFLAGS_WARN := -Wall -Wextra -Werror
CFLAGS_WARN += -Wundef
CFLAGS_WARN += -Wshadow
CFLAGS_WARN += -Wstrict-prototypes
CFLAGS_WARN += -Wmissing-prototypes

ifeq ($(DEBUG),1)
    CFLAGS_OPT := -O0 -g3
    CFLAGS_SAN := -fsanitize=$(SAN) -fno-omit-frame-pointer
    ifneq ($(findstring undefined,$(SAN)),)
        CFLAGS_SAN += -fno-sanitize-recover=undefined
    endif
else
    CFLAGS_OPT := -O2 -DNDEBUG
endif

CFLAGS_INC := -I include -I src

# -std=c17 hides POSIX functions in glibc. _DEFAULT_SOURCE shows them again.
CFLAGS_STD := -std=c17 -D_DEFAULT_SOURCE

CFLAGS  := $(CFLAGS_STD) $(CFLAGS_WARN) $(CFLAGS_OPT) $(CFLAGS_SAN) $(CFLAGS_INC)
LDFLAGS := $(CFLAGS_SAN)
ARFLAGS := rcs

# Tests: fewer warnings, so utest builds unchanged.
TEST_CFLAGS := $(CFLAGS_STD) -pthread -Wall -Wextra -Werror \
               $(CFLAGS_OPT) $(CFLAGS_SAN) $(CFLAGS_INC) -I test/utest
