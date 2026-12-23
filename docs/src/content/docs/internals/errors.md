---
title: Errors
description: How failures are reported by all layers.
sidebar:
  order: 9
---

A function that can fail returns `int`: 0 on success, a negative error code on failure. Every layer uses the same codes, so an error passes up unchanged.

## Failures

| Failure | Meaning |
|---|---|
| Cannot open | A file could not be opened: invalid path or access denied. |
| I/O | A system call on an open file failed. |
| Partial read | The file ended before the buffer was full. |
| Not a database | The file is not a lumesql database, or has an unsupported format version or page size. |
| Corrupt | The database is damaged: a page number is out of range, or the file is shorter than its page count. |
| Database full | The database has the maximum number of pages. |

## Usage

- An error is a failure the caller can expect: a bad path, a full disk.
- A bug in the engine is an `assert`, not an error.

:::note[Planned]
The code for each failure.
:::
