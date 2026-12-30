# lumesql - A minimal SQL database engine in C
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

MKDIR     := mk
SCRIPTDIR := scripts

include $(MKDIR)/config.mk
include $(MKDIR)/toolchain.mk

# One directory per mode, so debug and release objects never mix.
BUILDDIR := build/$(OS)/$(MODE)
OBJDIR   := $(BUILDDIR)/obj
DEPDIR   := $(BUILDDIR)/dep
LIBDIR   := $(BUILDDIR)/lib
BINDIR   := $(BUILDDIR)/bin

SRCDIR   := src
INCDIR   := include
SHELLDIR := $(SRCDIR)/shell
TESTDIR  := test

# Library: everything under src/ except the shell. Shell: src/shell/.
LIB_SRCS   := $(filter-out $(SHELLDIR)/%, $(shell find $(SRCDIR) -name '*.c' 2>/dev/null))
SHELL_SRCS := $(shell find $(SHELLDIR) -name '*.c' 2>/dev/null)
LIB_OBJS   := $(patsubst %.c, $(OBJDIR)/%.o, $(LIB_SRCS))
SHELL_OBJS := $(patsubst %.c, $(OBJDIR)/%.o, $(SHELL_SRCS))
TEST_SRCS  := $(shell find $(TESTDIR) -name '*.c' 2>/dev/null)
TEST_OBJS  := $(patsubst %.c, $(OBJDIR)/%.o, $(TEST_SRCS))

# Unit tests: one suite per test/unit/<suite>.c, except the runner.
# suites.h lists them for the runner.
UNITDIR  := $(TESTDIR)/unit
SUITES   := $(filter-out main, $(basename $(notdir $(wildcard $(UNITDIR)/*.c))))
GENDIR   := $(BUILDDIR)/gen
SUITES_H := $(GENDIR)/suites.h

DEPS       := $(patsubst $(OBJDIR)/%.o, $(DEPDIR)/%.d, $(LIB_OBJS) $(SHELL_OBJS) $(TEST_OBJS))

# qds is copied unchanged, so it is not formatted here.
FMT_SRCS := $(shell find $(INCDIR) $(SRCDIR) $(TESTDIR) \
                    \( -name '*.c' -o -name '*.h' \) -not -path '*/qds/*' 2>/dev/null)

STATIC_LIB := $(LIBDIR)/lib$(NAME).a
SHELL_BIN  := $(BINDIR)/$(NAME)
TEST_BIN   := $(BINDIR)/$(NAME)_test

# Generated headers: written into the source tree, git-ignored, kept by clean.
VERSION_H   := $(INCDIR)/$(NAME)/version.h
GEN_HDRS    := $(VERSION_H)

-include $(DEPS)

$(VERSION_H): $(VERSION_H).in $(MKDIR)/config.mk
	@sed -e 's/@VERSION_MAJOR@/$(VERSION_MAJOR)/g' \
	     -e 's/@VERSION_MINOR@/$(VERSION_MINOR)/g' \
	     -e 's/@VERSION_PATCH@/$(VERSION_PATCH)/g' \
	     -e 's/@VERSION@/$(VERSION)/g' $< > $@
	@echo "  GEN   $@"

# Order-only: generate before the first compile. Later changes reach objects
# through the dependency files.
$(LIB_OBJS) $(SHELL_OBJS) $(TEST_OBJS): | $(GEN_HDRS)

$(TEST_OBJS): CFLAGS := $(TEST_CFLAGS) -I $(GENDIR)

# Written while make reads this file, and only when a suite is added or removed.
# Removing the runner forces a rebuild: make 3.81 on macOS compares timestamps
# in whole seconds and could miss the change.
ifneq ($(filter test test-%, $(MAKECMDGOALS)),)
SUITES_LIST := $(foreach s,$(SUITES),LUMESQL_SUITE($(s)))
ifneq (x$(SUITES_LIST),x$(shell cat $(SUITES_H) 2>/dev/null || echo missing))
    $(shell rm -f $(OBJDIR)/$(UNITDIR)/main.o $(TEST_BIN); mkdir -p $(GENDIR); \
            printf 'LUMESQL_SUITE(%s)\n' $(SUITES) > $(SUITES_H))
endif
endif

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@) $(dir $(DEPDIR)/$*.d)
	@$(CC) $(CFLAGS) -MMD -MP -MF $(DEPDIR)/$*.d -MT $@ -c $< -o $@
	@echo "  CC    $<"

$(STATIC_LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@rm -f $@
	@$(AR) $(ARFLAGS) $@ $^
	@echo "  AR    $@"

# Link the library only once it has sources: an empty archive is an error.
LINK_LIBS := $(if $(LIB_SRCS),$(STATIC_LIB))

$(SHELL_BIN): $(SHELL_OBJS) $(LINK_LIBS)
	@mkdir -p $(dir $@)
	@$(CC) $(LDFLAGS) -o $@ $(SHELL_OBJS) $(LINK_LIBS)
	@echo "  LD    $@"

$(TEST_BIN): $(TEST_OBJS) $(LINK_LIBS)
	@mkdir -p $(dir $@)
	@$(CC) $(LDFLAGS) -pthread -o $@ $(TEST_OBJS) $(LINK_LIBS)
	@echo "  LD    $@"

.PHONY: all lib shell run test test-shell fmt fmt-check line clang doc doc-html docker docker-image docker-test clean version help
.DEFAULT_GOAL := help

all: $(GEN_HDRS) lib shell

ifeq ($(LIB_SRCS),)
lib:
	@echo "  SKIP  lib: no sources in $(SRCDIR)/"
else
lib: $(STATIC_LIB)
endif

ifeq ($(SHELL_SRCS),)
shell run:
	@echo "  SKIP  $@: no sources in $(SHELLDIR)/"
else
shell: $(SHELL_BIN)

run: shell
	@./$(SHELL_BIN) $(ARGS)
endif

ifeq ($(TEST_SRCS),)
test:
	@echo "  SKIP  test: no sources in $(TESTDIR)/"

test-%: test ;
else
test: $(TEST_BIN)
	@echo "  TEST  $(TEST_BIN)"
	@./$(TEST_BIN) $(ARGS)
	@$(MAKE) --no-print-directory test-shell VERBOSE=

# Lists every case. make test clears VERBOSE and shows only the suites.
test-shell: VERBOSE := -v
test-shell: $(SHELL_BIN)
	@echo "  TEST  $(SHELL_BIN)"
	@sh $(TESTDIR)/shell/run.sh $(VERBOSE) $(SHELL_BIN)

test-%: $(TEST_BIN)
	@echo "  TEST  $(TEST_BIN) $*"
	@./$(TEST_BIN) $*
endif

fmt:
	@$(if $(FMT_SRCS), $(CLANG_FORMAT) -i $(FMT_SRCS))
	@echo "  FMT   $(words $(FMT_SRCS)) files"

fmt-check:
	@$(if $(FMT_SRCS), $(CLANG_FORMAT) --dry-run -Werror $(FMT_SRCS))
	@echo "  FMT   $(words $(FMT_SRCS)) files ok"

line:
	@$(PYTHON) $(SCRIPTDIR)/linecount.py

clang:
	@$(MAKE) --no-print-directory clean
	@bear -- $(MAKE) --no-print-directory all

DOCDIR  := docs
DOCOUT  := build/docs
DOCPORT ?= 4321
NPM     ?= npm

$(DOCDIR)/node_modules/.stamp: $(DOCDIR)/package.json $(DOCDIR)/package-lock.json
	@cd $(DOCDIR) && $(NPM) ci --silent --no-audit --no-fund
	@touch $@

doc: $(DOCDIR)/node_modules/.stamp
	@cd $(DOCDIR) && $(NPM) run --silent dev -- --port $(DOCPORT) --open

doc-html: $(DOCDIR)/node_modules/.stamp
	@cd $(DOCDIR) && $(NPM) run --silent build >/dev/null
	@echo "  DOC   $(DOCOUT)/index.html"

docker-image:
	@docker build -t $(DOCKER_IMAGE) \
		--build-arg UID=$$(id -u) --build-arg GID=$$(id -g) - < Dockerfile

DOCKER_RUN := docker run --rm --hostname $(DOCKER_IMAGE) \
              --cap-add=SYS_PTRACE --security-opt seccomp=unconfined \
              -v "$(CURDIR)":/$(NAME) -w /$(NAME)

docker: docker-image
	@$(DOCKER_RUN) -it --name $(DOCKER_IMAGE) $(DOCKER_IMAGE)

# One directory and container per compiler and mode, so runs can go in parallel.
# Container: lumesql-test-gcc-debug.
docker-test: docker-image
	@$(DOCKER_RUN) --name $(DOCKER_IMAGE)-test-$(DOCKER_CC)-$(MODE) $(DOCKER_IMAGE) \
		make CC=$(DOCKER_CC) DEBUG=$(DEBUG) SAN=$(SAN) \
		     BUILDDIR=build/linux/$(DOCKER_CC)/$(MODE) all test

clean:
	@rm -rf build/$(OS)

version:
	@echo "$(NAME) v$(VERSION)"

help:
	@echo "$(NAME) - A minimal SQL database engine in C v$(VERSION)"
	@echo "Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved."
	@echo ""
	@echo "USAGE:"
	@echo "    make all                 - build the library and the shell"
	@echo "    make lib                 - build lib$(NAME).a"
	@echo "    make shell               - build the $(NAME) shell"
	@echo "    make run ARGS=<args>     - build and run the shell"
	@echo "    make DEBUG=0 <target>    - optimized build (default: DEBUG=1, -O0 -g3, $(SAN))"
	@echo "    make test                - build and run all tests"
	@echo "    make test-<suite>        - build and run one suite, listing every case (e.g. make test-file)"
	@echo "    make test-shell          - build the shell and test its commands, listing every case"
	@echo ""
	@echo "    make fmt                 - format sources with clang-format"
	@echo "    make fmt-check           - check formatting without changing files"
	@echo "    make line                - count source and header lines"
	@echo "    make clang               - generate compile_commands.json"
	@echo ""
	@echo "    make docker              - build the image and open a Linux shell with the repo mounted"
	@echo "    make docker-test         - build and test on Linux (DEBUG=0, DOCKER_CC=clang)"
	@echo "    make docker-image        - build the $(DOCKER_IMAGE) image"
	@echo ""
	@echo "    make doc                 - serve the docs at localhost:$(DOCPORT) with live reload"
	@echo "    make doc-html            - build the docs into $(DOCOUT)"
	@echo ""
	@echo "    make clean               - clean the build directory"
	@echo "    make version             - show the version"
	@echo "    make help                - show this help message"
	@echo ""
