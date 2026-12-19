---
title: Building
description: Build lumesql from source.
sidebar:
  order: 2
---

## Requirements

- A C++23 compiler: Clang 18+ or GCC 14+.
- GNU Make.
- Node.js 20+, only for the documentation.

## Documentation

```sh
make doc        # serve the docs at localhost:4321 with live reload
make doc-html   # build the docs into build/docs
```

:::note[Planned]
Build targets for the library, the shell and the tests are added with the first source code.
:::
