---
title: Testing
description: How lumesql is tested.
sidebar:
  order: 3
---

Unit tests use GoogleTest and live in `test/`, one `<name>_test.cpp` per component. The engine itself does not depend on it.

```sh
make test          # build and run all tests
make test-pager    # only the pager tests
```

`make test-<name>` builds and runs `test/<name>_*.cpp`. Every `<name>_test.cpp` gets such a target automatically, and `make help` lists them. Only that module's tests are compiled and linked, so it works while the tests of other modules do not build yet.

Debug builds run the tests with ASan and UBSan. GoogleTest is found in Homebrew's prefix or the system paths. Set `GTEST_PREFIX` for any other location.

## CI

Every push to `main` and every pull request builds the project and runs the tests, once in debug mode and once in release mode:

| System | Compilers |
|---|---|
| Linux, in the `lumesql` Docker image | GCC 14, Clang 19 |
| macOS | Apple Clang |

A separate job checks formatting. `make docker-test` runs the Linux tests locally, in the same image. See `.github/workflows/ci.yml`.

:::note[Planned]
SQL tests, crash tests and benchmarks.
:::
