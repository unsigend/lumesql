# lumesql - A minimal SQL database engine in modern C++
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

DOCDIR  := docs
DOCOUT  := build/docs
DOCPORT ?= 4321
NPM     ?= npm

.PHONY: doc doc-html clean help
.DEFAULT_GOAL := help

$(DOCDIR)/node_modules/.stamp: $(DOCDIR)/package.json $(DOCDIR)/package-lock.json
	@cd $(DOCDIR) && $(NPM) ci --silent --no-audit --no-fund
	@touch $@

doc: $(DOCDIR)/node_modules/.stamp
	@cd $(DOCDIR) && $(NPM) run --silent dev -- --port $(DOCPORT) --open

doc-html: $(DOCDIR)/node_modules/.stamp
	@cd $(DOCDIR) && $(NPM) run --silent build >/dev/null
	@echo "  DOC   $(DOCOUT)/index.html"

clean:
	@rm -rf build

help:
	@echo "lumesql - A minimal SQL database engine in modern C++"
	@echo "Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved."
	@echo ""
	@echo "USAGE:"
	@echo "    make doc                 - serve the docs at localhost:$(DOCPORT) with live reload"
	@echo "    make doc-html            - build the docs into $(DOCOUT)"
	@echo ""
	@echo "    make clean               - clean the build directory"
	@echo "    make help                - show this help message"
	@echo ""
