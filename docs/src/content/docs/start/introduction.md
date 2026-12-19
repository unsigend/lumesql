---
title: Introduction
description: What lumesql is, what it aims to be and where it stands.
sidebar:
  order: 1
---

lumesql is a minimal, embedded SQL database engine written in C++23. It follows the architecture of SQLite: a single-file database, accessed through a library or an interactive shell.

The project has two goals:

- **A working engine.** A usable database with a documented file format, a stable API and a test suite.
- **Understanding.** Each layer is built from first principles and documented, so the design can be read alongside the code.

## Status

lumesql is in early development. Nothing is stable yet: the file format, the API and the supported SQL can all change.

## Where to go next

- [Building](../building/): compile lumesql from source.
- [Architecture](../../internals/architecture/): how the engine is organized.
