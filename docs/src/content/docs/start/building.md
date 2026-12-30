---
title: Building
description: Build lumesql from source.
sidebar:
  order: 2
---

## Requirements

- A C17 compiler: Clang or GCC.
- GNU Make.
- Node.js 22+, only for the documentation.

## Build

```sh
make all            # library and shell, debug build with ASan and UBSan
make DEBUG=0 all    # optimized build
make run            # build and start the shell
make test           # build and run all tests
make test-file      # one suite, listing every case
make test-shell     # the commands of the shell
make DEBUG=0 test   # all tests, optimized build
```

| Output | Path |
|---|---|
| Static library | `build/<os>/<mode>/lib/liblumesql.a` |
| Shell | `build/<os>/<mode>/bin/lumesql` |

`<mode>` is `debug` or `release`. Run `make help` for every target.

## Docker

The `lumesql` image has everything needed to build and test on Linux: GCC, Clang, GDB and Valgrind. CI uses the same image.

```sh
make docker                       # open a shell with the repo mounted
make docker-test                  # build and test, GCC, debug
make docker-test DEBUG=0          # optimized build
make docker-test DOCKER_CC=clang  # Clang
```

## Source layout

| Path | Contents |
|---|---|
| `include/lumesql/` | Public headers |
| `src/` | Engine sources and private headers |
| `src/shell/` | The `lumesql` shell |
| `test/` | Tests |

## Documentation

```sh
make doc        # serve the docs at localhost:4321 with live reload
make doc-html   # build the docs into build/docs
```
