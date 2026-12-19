<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <img src="assets/logo-light.svg" alt="lumesql" width="420">
  </picture>
</p>

<p align="center">
  A minimal SQL database engine written in modern C++, built to understand
  how a database works from the inside.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-early%20development-f59e0b" alt="status">
  <img src="https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white" alt="C++23">
  <img src="https://img.shields.io/badge/platform-Linux%20%7C%20macOS-lightgrey" alt="platform">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/unsigend/lumesql?color=green" alt="license"></a>
</p>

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

Requires a C++23 compiler (Clang 18+ or GCC 14+) and GNU Make. Node.js 20+ is needed only for the docs.

Build targets for the library, the shell and the tests come with the first source code.

## Make targets

| Target | Description |
|---|---|
| `make doc` | Serve the docs at `localhost:4321` with live reload |
| `make doc-html` | Build the docs into `build/docs` |
| `make clean` | Remove `build/` |

## Documentation

The docs live in [`docs/`](docs/) and are built with [Astro Starlight](https://starlight.astro.build/). Run `make doc` to browse them locally.

## License

Copyright © 2026 - 2027 Yixiang Qiu.

Released under the [GNU General Public License v3.0 or later](LICENSE).
