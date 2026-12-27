---
title: Conventions
description: Code and documentation conventions.
sidebar:
  order: 2
---

The code style follows [qds](https://github.com/unsigend/qds).

## Language

- C17, compiled with `-std=c17`. POSIX for file access.
- No third-party dependencies.
- Warnings are errors.

## Naming

- `snake_case` for functions, variables, types and files.
- Functions visible outside their file start with `lumesql_`.
- Functions used in one file only are `static` and have no prefix.
- Types are plain structs, `struct lumesql_<name>`, without typedefs.
- Constants and macros are `LUMESQL_UPPER` in headers, `UPPER` inside a source file.

## Errors

- A function that can fail returns `int`: 0 on success, a negative error code on failure. System errors use `<errno.h>`, such as `-EIO`. Failures without an errno use `<lumesql/error.h>`, such as `-LUMESQL_ECORRUPT`. See [Errors](../../internals/errors/).
- Results come back through out-parameters.
- Simple getters return the value directly.

## Lifetime

- The caller allocates the struct. `init` or `open` sets it up, `free` or `close` releases what it owns.

## Files

- Public headers are in `include/lumesql/`, private headers in `src/`.
- Include guards are named after the file: `LUMESQL_VERSION_H` for `lumesql/version.h`.
- Project headers are included with angle brackets: `#include <lumesql/version.h>`.
- Every source file starts with the GPL-3.0 notice.
- Formatting is defined by `.clang-format`. Run `make fmt`.

## Build

- GNU Make.
- The version is set in `mk/config.mk`. Make generates `include/lumesql/version.h` from `version.h.in`.
