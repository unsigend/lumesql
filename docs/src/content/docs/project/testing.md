---
title: Testing
description: How lumesql is tested.
sidebar:
  order: 3
---

Tests live in `test/` and will use utest, the unit test framework from [util](https://github.com/unsigend/util). There are no tests yet.

```sh
make test          # build and run all tests
make DEBUG=0 test  # optimized build
```

Debug builds run the tests with ASan and UBSan.

## CI

Every push to `main` and every pull request builds the project and runs the tests, once in debug mode and once in release mode:

| System | Compilers |
|---|---|
| Linux, in the `lumesql` Docker image | GCC, Clang |
| macOS | Apple Clang |

A separate job checks formatting. `make docker-test` runs the Linux tests locally, in the same image. See `.github/workflows/ci.yml`.

:::note[Planned]
Unit tests, SQL tests, crash tests and benchmarks.
:::
