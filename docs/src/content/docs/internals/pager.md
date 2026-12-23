---
title: Pager
description: Numbered pages, cached in memory.
sidebar:
  order: 4
---

Defined in `src/pager.hpp`.

The pager splits the database file into fixed-size pages and keeps the used ones in memory. The [B-tree](../btree/) asks for pages by number and never sees the file. The pager reads and writes it through the [OS interface](../os-interface/).

## Synopsis

```cpp
namespace lumesql
{

using page_id = std::uint32_t;
inline constexpr std::size_t page_size = 4096;

class page
{
public:
    page(page&& other) noexcept;
    page& operator=(page&& other) noexcept;
    ~page();

    page_id id() const;
    std::span<const std::byte, page_size> data() const;
    std::span<std::byte, page_size> mutable_data();
};

class pager
{
public:
    static std::expected<pager, error> open(const std::filesystem::path& path);

    pager(pager&& other) noexcept;
    pager& operator=(pager&& other) noexcept;
    ~pager();

    std::expected<page, error> get(page_id id);
    std::expected<page, error> allocate();
    std::expected<void, error> flush();
    page_id page_count() const;
};

} // namespace lumesql
```

- **`pager`** owns the file and the cached pages. It can be moved but not copied. Destroying it does not [`flush`](#pagerflush): unflushed changes are lost.
- **`page`** is a handle to one cached page. It can be moved but not copied. Only the pager creates one. It must not be used after its pager is destroyed. Moving the pager is fine.

Page 0 holds the [file header](../file-format/#header) and belongs to the pager. Other layers use pages 1 to `page_count() - 1`, so they can use 0 to mean "no page".

Functions that return `std::expected` are `[[nodiscard]]`. Error values are listed in [Errors](../errors/).

## Opening

### `pager::open`

```cpp
static std::expected<pager, error> open(const std::filesystem::path& path);
```

Opens the database at `path`. Creates the file if it does not exist.

- A new or empty file is a new database with a page count of 1. Its header is written by the first [`flush`](#pagerflush).
- Extra bytes after the last page are ignored.

**Returns:** the open pager.

**Errors:**

- `not_a_db` if the magic, format version or page size is wrong, or the file is too short to hold a header.
- `corrupt` if the page count is 0, or the file is shorter than its page count.
- `cannot_open`, `io` or `partial_read` from the [OS interface](../os-interface/).

## Pages

### `pager::get`

```cpp
std::expected<page, error> get(page_id id);
```

Gives access to page `id`. Reads it from the file if it is not in memory yet.

- Two handles to the same page share its bytes.

**Returns:** a handle to the page.

**Errors:** the page is not cached after an error.

- `corrupt` if `id` is 0 or not less than [`page_count`](#pagerpage_count). Page numbers come from the file, so a bad one means a damaged file.
- `io` or `partial_read` if the page cannot be read.

### `pager::allocate`

```cpp
std::expected<page, error> allocate();
```

Adds a page at the end of the database. All its bytes are zero, and it is marked changed. The file grows at the next [`flush`](#pagerflush).

**Returns:** a handle to the new page. Its number is the old page count.

### `pager::page_count`

```cpp
page_id page_count() const;
```

**Returns:** the number of pages, including page 0 and pages not flushed yet.

## Saving

### `pager::flush`

```cpp
std::expected<void, error> flush();
```

Writes every changed page and the file header, then syncs the file. This is the only function that writes to the file.

- It is not atomic: a crash during `flush` can leave some pages old and some new.

**Returns:** nothing. The changes survive a power failure.

**Errors:** `io` if a write or the sync fails. Some pages may already be written.

## Page handle

### `page::id`

```cpp
page_id id() const;
```

**Returns:** the page number.

### `page::data`

```cpp
std::span<const std::byte, page_size> data() const;
```

**Returns:** the bytes of the page, read-only.

### `page::mutable_data`

```cpp
std::span<std::byte, page_size> mutable_data();
```

Marks the page changed, so the next [`flush`](#pagerflush) writes it. Use [`data`](#pagedata) for reading, or the page is written for nothing.

- After a `flush`, call it again before changing the page. Writing through an older span does not mark the page.

**Returns:** the bytes of the page, writable.

## Example

```cpp
std::expected<void, error> add_page(pager& db)
{
    auto p = db.allocate();
    if (!p)
        return std::unexpected(p.error());

    p->mutable_data()[0] = std::byte{42};
    return db.flush();
}
```

## Implementation

- **Location:** page `n` starts at byte `n * page_size`.
- **Cache:** a map from page number to a `frame`, which holds the bytes and the changed flag. Each frame is allocated on its own, so its address does not change when the map grows or the pager moves.

## See also

- `test/pager_test.cpp`: the behavior above as tests.
- [File format](../file-format/).
- SQLite, [Database File Format](https://sqlite.org/fileformat2.html). lumesql uses its own format.
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.

:::note[Planned]
A cache size limit with eviction: for now every page stays in memory once used. Journaling and recovery.
:::
