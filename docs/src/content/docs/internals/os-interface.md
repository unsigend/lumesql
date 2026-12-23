---
title: OS interface
description: File access for the layers above.
sidebar:
  order: 2
---

The lowest layer. It gives access to an open file that can be read and written at any byte offset. The [pager](../pager/) is built on it. No other layer makes file system calls.

## Operations

| Operation | System call |
|---|---|
| Open | `open` with `O_RDWR`, `O_CREAT`, `O_CLOEXEC` |
| Read at an offset | `pread` |
| Write at an offset | `pwrite` |
| Sync | `fcntl` with `F_FULLFSYNC` on macOS, `fsync` elsewhere |
| Size | `fstat` |

- **Open** creates the file if it does not exist. Existing content is kept. Missing directories are not created.
- **Read** fills the whole buffer. It is an error if the file ends first.
- **Write** past the end grows the file. A gap before the offset reads as zeros.
- **Sync** forces written data to the disk. Until it succeeds, the data may be lost in a power failure.

## Implementation

- **Short transfers:** `pread` and `pwrite` may handle fewer bytes than asked. Both are repeated until the whole buffer is done.
- **Signals:** a call interrupted by a signal (`EINTR`) is repeated.
- **macOS:** `fsync` leaves data in the drive's own cache. `F_FULLFSYNC` writes it out, and is slower.

## See also

- [Errors](../errors/).
- SQLite, [The SQLite OS Interface or "VFS"](https://sqlite.org/vfs.html).

:::note[Planned]
The functions, and file locking.
:::
