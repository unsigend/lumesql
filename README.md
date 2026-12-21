<br>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <img src="assets/logo-light.svg" alt="lumesql" width="360">
  </picture>
</p>

<br>

<p align="center">
  <b>A minimal SQL database engine written in modern C++.</b>
  <br>
  Built to understand how a database works from the inside.
</p>

<br>

<p align="center">
  <img src="https://img.shields.io/badge/status-early%20development-f59e0b" alt="status">
  <img src="https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white" alt="C++23">
  <img src="https://img.shields.io/badge/platform-Linux%20%7C%20macOS-lightgrey" alt="platform">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/unsigend/lumesql?color=green" alt="license"></a>
</p>

<br>

---

> [!WARNING]
> lumesql is in early development. The file format, the API and the supported SQL can all change.

## Goals

- **Embedded:** a serverless engine that stores a whole database in a single file.
- **Modern C++:** C++23, with clear ownership, value types and explicit error handling.
- **Documented internals:** every layer comes with a design page, what it does, how it works and why.
- **Minimal:** no dependencies beyond the C++ standard library. Built with GNU Make.

## Architecture

lumesql follows the layered design of SQLite.

| Layer | Role |
|---|---|
| SQL compiler | Turns SQL text into a program for the virtual machine. |
| Virtual machine | Runs the compiled program. |
| B-tree | Stores tables and indexes as trees of pages. |
| Pager | Reads, caches and writes fixed-size pages. Handles transactions. |
| OS interface | File access and locking. |

## Build

Requires a C++23 compiler (Clang 18+ or GCC 14+) and GNU Make. Node.js 22+ is needed only for the docs.

```sh
make all            # library and shell, debug build with ASan and UBSan
make DEBUG=0 all    # optimized build
make run            # build and start the shell
```

Output goes to `build/<os>/`: `lib/liblumesql.a` and `bin/lumesql`.

## Layout

| Path | Contents |
|---|---|
| `include/lumesql/` | Public headers |
| `src/` | Engine sources and private headers |
| `src/shell/` | The `lumesql` shell |
| `test/` | Tests |
| `docs/` | Documentation site |

## Make targets

| Target | Description |
|---|---|
| `make all` | Build the library and the shell |
| `make lib` | Build `liblumesql.a` |
| `make shell` | Build the `lumesql` shell |
| `make run ARGS=<args>` | Build and run the shell |
| `make DEBUG=0 <target>` | Optimized build. Default is `DEBUG=1`: `-O0 -g3` with sanitizers (`SAN=address,undefined`) |
| `make test` | Run the tests |
| `make fmt` | Format sources with clang-format |
| `make fmt-check` | Check formatting without changing files |
| `make line` | Count source and header lines |
| `make clang` | Generate `compile_commands.json` |
| `make doc` | Serve the docs at `localhost:4321` with live reload |
| `make doc-html` | Build the docs into `build/docs` |
| `make clean` | Remove `build/<os>/` |
| `make version` | Print the version |

## Documentation

Read it at [lumesql.yixiangqiu.dev](https://lumesql.yixiangqiu.dev/). The sources live in [`docs/`](docs/) and are built with [Astro Starlight](https://starlight.astro.build/). Run `make doc` to browse them locally. Every push to `main` that changes `docs/` deploys them to GitHub Pages.

## License

Copyright © 2026 - 2027 Yixiang Qiu.

Released under the [GNU General Public License v3.0 or later](LICENSE).
