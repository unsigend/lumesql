---
title: Testing
description: How lumesql is tested.
sidebar:
  order: 3
---

Tests use utest, the unit test framework from [util](https://github.com/unsigend/util).

| Path | Contents |
|---|---|
| `test/unit/<suite>.c` | One suite per source file, such as `file.c` for `src/file.c` |
| `test/unit/main.c` | The runner |
| `test/shell/run.sh` | Pipes commands into the shell and compares the output, one suite per command |
| `test/shell/utest.sh` | Test helpers for `sh`, with the output of utest |
| `test/utest/` | A copy of utest |

```sh
make test          # build and run all tests
make test-file     # one suite, listing every case
make test-shell    # the commands of the shell
make DEBUG=0 test  # optimized build
```

Debug builds run the tests with ASan and UBSan.

## Adding a suite

Create `test/unit/<suite>.c` and define `UTEST_SUITE(<suite>)` in it. Make finds the file and adds it to the runner.

The internals pages are the specification: a test checks what the page says, not how the code does it. Suites run in parallel, so a suite must not depend on another or change process-wide state.

## CI

Every push to `main` and every pull request builds the project and runs the tests on Linux, in the `lumesql` Docker image. One job covers GCC and Clang, each in debug and release mode.

A separate job checks formatting. `make docker-test` runs the same tests locally, in the same image. See `.github/workflows/ci.yml`.

:::note[Planned]
SQL tests, crash tests and benchmarks.
:::
