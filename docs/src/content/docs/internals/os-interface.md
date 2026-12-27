---
title: OS interface
description: File access for the layers above.
sidebar:
  order: 2
---

Defined in `src/file.h`.

The lowest layer: an open file, read and written at any byte offset. The [pager](../pager/) is built on it. No other layer makes file system calls.

## Synopsis

```c
struct lumesql_file {
    int fd; /* -1 if closed */
};
```

- An open file owns its descriptor. Do not copy the struct.
- Functions that return `int` return 0, or a negative [error code](../errors/). A failed system call returns its errno.
- Except for `lumesql_file_close`, using a closed file fails with `-EBADF`.

## Lifecycle

### `lumesql_file_open`

```c
int lumesql_file_open(struct lumesql_file *file, const char *path);
```

Opens the file at `path` for reading and writing. Creates it with mode `0644` if it does not exist. Existing content is kept, missing directories are not created.

**Returns:** 0, or the errno of `open`, such as `-ENOENT` or `-EACCES`. On failure `file` is closed.

### `lumesql_file_close`

```c
void lumesql_file_close(struct lumesql_file *file);
```

Closes the file. Does nothing if it is already closed. Does not sync and reports no errors: call [`lumesql_file_sync`](#lumesql_file_sync) first.

## Operations

`offset + size` must not exceed `INT64_MAX`. If `size` is 0, reads and writes do nothing, and `buf` may be `NULL`.

### `lumesql_file_read`

```c
int lumesql_file_read(const struct lumesql_file *file, void *buf,
                      size_t size, uint64_t offset);
```

Reads exactly `size` bytes at `offset` into `buf`.

**Returns:** 0, `-LUMESQL_ESHORTREAD` if the file ends first, or the errno of `pread`. On failure the content of `buf` is unspecified.

### `lumesql_file_write`

```c
int lumesql_file_write(const struct lumesql_file *file, const void *buf,
                       size_t size, uint64_t offset);
```

Writes exactly `size` bytes from `buf` at `offset`. Writing past the end grows the file, and a gap reads as zeros.

**Returns:** 0, or the errno of `pwrite`, such as `-ENOSPC`. On failure part of `buf` may be written.

### `lumesql_file_sync`

```c
int lumesql_file_sync(const struct lumesql_file *file);
```

Forces written data to the disk. Until it succeeds, a power failure can lose that data.

**Returns:** 0, or the errno of the system call, such as `-EIO`.

### `lumesql_file_size`

```c
int lumesql_file_size(const struct lumesql_file *file, uint64_t *size);
```

Stores the size of the file in bytes in `*size`.

**Returns:** 0, or the errno of `fstat`. On failure `*size` is unchanged.

## Example

```c
struct lumesql_file file;
int err = lumesql_file_open(&file, "test.db");

if (err < 0)
    return err;
err = lumesql_file_write(&file, data, size, 0);
if (err == 0)
    err = lumesql_file_sync(&file);
lumesql_file_close(&file);
return err;
```

## Implementation

- `pread` and `pwrite` may handle fewer bytes than asked. Both are repeated until the buffer is done.
- A call interrupted by a signal (`EINTR`) is repeated, except `close`: on Linux the descriptor is already released.
- Sync uses `F_FULLFSYNC` on macOS, where `fsync` leaves data in the drive's cache, and `fsync` elsewhere.

## See also

- `test/unit/file.c`: the behavior above as tests.
- SQLite, [The SQLite OS Interface or "VFS"](https://sqlite.org/vfs.html).

:::note[Planned]
File locking.
:::
