---
title: OS interface
description: File access for the layers above.
sidebar:
  order: 2
---

Defined in `src/file.hpp`.

The lowest layer. It provides one class, `file`: an open file that can be read and written at any byte offset. The [pager](../pager/) is built on it. No other layer makes file system calls.

## Synopsis

```cpp
namespace lumesql
{

class file
{
public:
    static std::expected<file, error> open(const std::filesystem::path& path);

    file(file&& other) noexcept;
    file& operator=(file&& other) noexcept;
    ~file();

    std::expected<void, error> read_at(std::span<std::byte> buf,
                                       std::uint64_t offset);
    std::expected<void, error> write_at(std::span<const std::byte> buf,
                                        std::uint64_t offset);
    std::expected<void, error> sync();
    std::expected<std::uint64_t, error> size() const;
};

} // namespace lumesql
```

A `file` owns one open descriptor. It can be moved but not copied. There is no closed state to check: [`open`](#open) returns an open file or an error.

Functions that return `std::expected` are `[[nodiscard]]`. Error values are listed in [Errors](../errors/).

## Creation

### `open`

```cpp
static std::expected<file, error> open(const std::filesystem::path& path);
```

Opens the file at `path` for reading and writing. Creates it if it does not exist.

- Existing content is kept.
- Missing directories are not created.

**Returns:** the open file.

**Errors:** `cannot_open` if the path is invalid, is a directory, or access is denied.

## Ownership

### Move constructor

```cpp
file(file&& other) noexcept;
```

Takes the descriptor from `other`. Afterwards `other` owns nothing: it can only be destroyed or assigned to. Any other call on it is undefined behavior, caught by an assertion in debug builds.

### Move assignment

```cpp
file& operator=(file&& other) noexcept;
```

Closes the current descriptor, then takes the one from `other`. Assigning a file to itself does nothing.

**Returns:** `*this`.

### Destructor

```cpp
~file();
```

Closes the descriptor, if there is one. Does not [`sync`](#sync).

## Input and output

### `read_at`

```cpp
std::expected<void, error> read_at(std::span<std::byte> buf,
                                   std::uint64_t offset);
```

Fills all of `buf` with the bytes starting at `offset`. An empty `buf` does nothing.

**Returns:** nothing.

**Errors:** the content of `buf` is unspecified after an error.

- `partial_read` if the file ends before `buf` is full.
- `io` if the system call fails.

### `write_at`

```cpp
std::expected<void, error> write_at(std::span<const std::byte> buf,
                                    std::uint64_t offset);
```

Writes all of `buf` starting at `offset`. An empty `buf` does nothing.

- Writing past the end grows the file. A gap before `offset` reads as zeros.
- The data may be lost in a power failure until [`sync`](#sync) succeeds.

**Returns:** nothing.

**Errors:** `io` if the system call fails. Part of `buf` may already be written.

### `sync`

```cpp
std::expected<void, error> sync();
```

Forces all written data to the disk. Data written before a successful `sync` survives a power failure.

**Returns:** nothing.

**Errors:** `io` if the system call fails.

### `size`

```cpp
std::expected<std::uint64_t, error> size() const;
```

**Returns:** the size of the file in bytes.

**Errors:** `io` if the system call fails.

## Example

```cpp
std::expected<void, error> save(std::span<const std::byte> data)
{
    auto db = file::open("test.db");
    if (!db)
        return std::unexpected(db.error());

    if (auto result = db->write_at(data, 0); !result)
        return result;

    return db->sync();
}
```

## Implementation

| Function | System call |
|---|---|
| `open` | `open` with `O_RDWR`, `O_CREAT`, `O_CLOEXEC` |
| `read_at` | `pread` |
| `write_at` | `pwrite` |
| `sync` | `fcntl` with `F_FULLFSYNC` on macOS, `fsync` elsewhere |
| `size` | `fstat` |

- **Short transfers:** `pread` and `pwrite` may handle fewer bytes than asked. Both are repeated until the whole buffer is done.
- **Signals:** a call interrupted by a signal (`EINTR`) is repeated.
- **macOS:** `fsync` leaves data in the drive's own cache. `F_FULLFSYNC` writes it out, and is slower.

## See also

- `test/file_test.cpp`: the behavior above as tests.
- SQLite, [The SQLite OS Interface or "VFS"](https://sqlite.org/vfs.html).

:::note[Planned]
File locking.
:::
