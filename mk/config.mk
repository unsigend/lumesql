# lumesql - A minimal SQL database engine in modern C++
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later

NAME          := lumesql
VERSION_MAJOR := 0
VERSION_MINOR := 1
VERSION_PATCH := 0
VERSION       := $(VERSION_MAJOR).$(VERSION_MINOR).$(VERSION_PATCH)

# DEBUG=1: -O0 -g3 with sanitizers. DEBUG=0: optimized release build.
DEBUG ?= 1
SAN   ?= address,undefined
MODE  := $(if $(filter 1,$(DEBUG)),debug,release)

# Docker image and container name. DOCKER_CXX: g++-14 or clang++-19.
DOCKER_IMAGE := $(NAME)
DOCKER_CXX   ?= g++-14
