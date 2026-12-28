---
title: Errors
description: How failures are reported by all layers.
sidebar:
  order: 10
---

Defined in `include/lumesql/error.h`.

A function that can fail returns `int`: 0 on success, a negative error code on failure. A failed system call returns its errno, such as `-EIO`. Other failures use the codes below, negated the same way: `-LUMESQL_ECORRUPT`. Errors pass up through the layers unchanged.

## Codes

| Code | Value | Meaning |
|---|---|---|
| `LUMESQL_ESHORTREAD` | 10001 | The file ended before the buffer was full. |
| `LUMESQL_ENOTDB` | 10002 | Not a lumesql database, or an unsupported format version or page size. |
| `LUMESQL_ECORRUPT` | 10003 | The database is damaged: a page number is out of range, or the file is shorter than its page count. |
| `LUMESQL_EFULL` | 10004 | The database has the maximum number of pages. |

- The values are above every errno on Linux and macOS. `strerror` does not know them.
- An error is a failure the caller can expect, such as a full disk. A bug in the engine is an `assert`.
