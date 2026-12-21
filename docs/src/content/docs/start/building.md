---
title: Building
description: Build lumesql from source.
sidebar:
  order: 2
---

## Requirements

- A C++23 compiler: Clang 18+ or GCC 14+.
- GNU Make.
- Node.js 22+, only for the documentation.

## Build

```sh
make all            # library and shell, debug build with ASan and UBSan
make DEBUG=0 all    # optimized build
make run            # build and start the shell
```

| Output | Path |
|---|---|
| Static library | `build/<os>/lib/liblumesql.a` |
| Shell | `build/<os>/bin/lumesql` |

Run `make help` for every target.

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
