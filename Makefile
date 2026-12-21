# lumesql - A minimal SQL database engine in modern C++
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

MKDIR     := mk
SCRIPTDIR := scripts

include $(MKDIR)/config.mk
include $(MKDIR)/toolchain.mk

BUILDDIR := build/$(OS)
OBJDIR   := $(BUILDDIR)/obj
DEPDIR   := $(BUILDDIR)/dep
LIBDIR   := $(BUILDDIR)/lib
BINDIR   := $(BUILDDIR)/bin

SRCDIR   := src
INCDIR   := include
SHELLDIR := $(SRCDIR)/shell
TESTDIR  := test

# Library: everything under src/ except the shell. Shell: src/shell/.
LIB_SRCS   := $(filter-out $(SHELLDIR)/%, $(shell find $(SRCDIR) -name '*.cpp' 2>/dev/null))
SHELL_SRCS := $(shell find $(SHELLDIR) -name '*.cpp' 2>/dev/null)
LIB_OBJS   := $(patsubst %.cpp, $(OBJDIR)/%.o, $(LIB_SRCS))
SHELL_OBJS := $(patsubst %.cpp, $(OBJDIR)/%.o, $(SHELL_SRCS))
DEPS       := $(patsubst $(OBJDIR)/%.o, $(DEPDIR)/%.d, $(LIB_OBJS) $(SHELL_OBJS))

FMT_SRCS := $(shell find $(INCDIR) $(SRCDIR) $(TESTDIR) \
                    \( -name '*.cpp' -o -name '*.hpp' \) 2>/dev/null)

STATIC_LIB := $(LIBDIR)/lib$(NAME).a
SHELL_BIN  := $(BINDIR)/$(NAME)

# Generated headers: written into the source tree, git-ignored, kept by clean.
VERSION_HPP := $(INCDIR)/$(NAME)/version.hpp
GEN_HDRS    := $(VERSION_HPP)

-include $(DEPS)

$(VERSION_HPP): $(VERSION_HPP).in $(MKDIR)/config.mk
	@sed -e 's/@VERSION_MAJOR@/$(VERSION_MAJOR)/g' \
	     -e 's/@VERSION_MINOR@/$(VERSION_MINOR)/g' \
	     -e 's/@VERSION_PATCH@/$(VERSION_PATCH)/g' \
	     -e 's/@VERSION@/$(VERSION)/g' $< > $@
	@echo "  GEN   $@"

# Order-only: generate before the first compile. Later changes reach objects
# through the dependency files.
$(LIB_OBJS) $(SHELL_OBJS): | $(GEN_HDRS)

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@) $(dir $(DEPDIR)/$*.d)
	@$(CXX) $(CXXFLAGS) -MMD -MP -MF $(DEPDIR)/$*.d -MT $@ -c $< -o $@
	@echo "  CXX   $<"

$(STATIC_LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@rm -f $@
	@$(AR) $(ARFLAGS) $@ $^
	@echo "  AR    $@"

# Link the library only once it has sources: an empty archive is an error.
SHELL_LIBS := $(if $(LIB_SRCS),$(STATIC_LIB))

$(SHELL_BIN): $(SHELL_OBJS) $(SHELL_LIBS)
	@mkdir -p $(dir $@)
	@$(CXX) $(LDFLAGS) -o $@ $(SHELL_OBJS) $(SHELL_LIBS)
	@echo "  LD    $@"

.PHONY: all lib shell run test fmt fmt-check line clang doc doc-html clean version help
.DEFAULT_GOAL := help

all: $(GEN_HDRS) lib shell

ifeq ($(LIB_SRCS),)
lib:
	@echo "  SKIP  lib: no sources in $(SRCDIR)/"
else
lib: $(STATIC_LIB)
endif

ifeq ($(SHELL_SRCS),)
shell:
	@echo "  SKIP  shell: no sources in $(SHELLDIR)/"
else
shell: $(SHELL_BIN)
endif

run: shell
	@./$(SHELL_BIN) $(ARGS)

test:
	@echo "  TEST  no tests yet"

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

clean:
	@rm -rf $(BUILDDIR)

version:
	@echo "$(NAME) v$(VERSION)"

help:
	@echo "$(NAME) - A minimal SQL database engine in modern C++ v$(VERSION)"
	@echo "Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved."
	@echo ""
	@echo "USAGE:"
	@echo "    make all                 - build the library and the shell"
	@echo "    make lib                 - build lib$(NAME).a"
	@echo "    make shell               - build the $(NAME) shell"
	@echo "    make run ARGS=<args>     - build and run the shell"
	@echo "    make DEBUG=0 <target>    - optimized build (default: DEBUG=1, -O0 -g3, $(SAN))"
	@echo "    make test                - run the tests"
	@echo ""
	@echo "    make fmt                 - format sources with clang-format"
	@echo "    make fmt-check           - check formatting without changing files"
	@echo "    make line                - count source and header lines"
	@echo "    make clang               - generate compile_commands.json"
	@echo ""
	@echo "    make doc                 - serve the docs at localhost:$(DOCPORT) with live reload"
	@echo "    make doc-html            - build the docs into $(DOCOUT)"
	@echo ""
	@echo "    make clean               - clean the build directory"
	@echo "    make version             - show the version"
	@echo "    make help                - show this help message"
	@echo ""
