---
title: Errors
description: The error type shared by all layers.
sidebar:
  order: 9
---

Defined in `src/error.hpp`.

Every layer reports failure with the same type, so an error passes up unchanged.

## Synopsis

```cpp
namespace lumesql
{

enum class error {
    cannot_open,
    io,
    partial_read,
    not_a_db,
    corrupt,
};

} // namespace lumesql
```

## Values

| Value | Meaning |
|---|---|
| `cannot_open` | A file could not be opened: invalid path or access denied. |
| `io` | A system call on an open file failed. |
| `partial_read` | The file ended before the buffer was full. |
| `not_a_db` | The file is not a lumesql database, or has an unsupported format version or page size. |
| `corrupt` | The database is damaged: a page number is out of range, or the file is shorter than its page count. |

## Usage

A function that can fail returns `std::expected<T, error>`, marked `[[nodiscard]]`. The caller handles the error or returns it:

```cpp
auto db = file::open(path);
if (!db)
    return std::unexpected(db.error());
```

- `error` is for failures the caller can expect: a bad path, a full disk.
- A bug in the engine is an `assert`, not an `error`.
- No exceptions are thrown for either.
