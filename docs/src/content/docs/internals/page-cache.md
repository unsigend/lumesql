---
title: Page cache
description: Pages in memory, found by page number.
sidebar:
  order: 5
---

Defined in `src/pcache.h`.

The pages that are in memory, found by page number. It is part of the [pager](../pager/), its only user. The cache manages memory and never touches the file: the pager reads and writes the pages.

## Synopsis

```c
#define LUMESQL_PAGE_SIZE 4096

struct lumesql_page {
    uint32_t pgno;
    bool dirty;
    uint8_t data[LUMESQL_PAGE_SIZE];
};

struct lumesql_pcache {
    struct qds_chaintbl pages; /* &page->pgno to page */
};
```

- The cache owns its pages. A page is valid until `lumesql_pcache_del` or `lumesql_pcache_free` releases it, and its address does not change.
- `pgno` is set by the cache. Do not change it.
- `dirty` means the page differs from the file. The cache clears it in a new page, after that the caller sets and clears it.
- Any page number is accepted, including 0. The pager checks the range.
- The number of pages is not limited.

## Lifecycle

### `lumesql_pcache_init`

```c
int lumesql_pcache_init(struct lumesql_pcache *cache);
```

Sets up an empty cache.

**Returns:** 0, or a negative [error code](../errors/). On failure there is nothing to free.

### `lumesql_pcache_free`

```c
void lumesql_pcache_free(struct lumesql_pcache *cache);
```

Releases the cache and all its pages. Dirty pages are discarded. The cache can then only be passed to `lumesql_pcache_init`.

## Pages

### `lumesql_pcache_find`

```c
struct lumesql_page *lumesql_pcache_find(const struct lumesql_pcache *cache,
                                         uint32_t pgno);
```

Finds page `pgno`.

**Returns:** the page, or `NULL` if it is not cached.

### `lumesql_pcache_add`

```c
int lumesql_pcache_add(struct lumesql_pcache *cache, uint32_t pgno,
                       struct lumesql_page **page);
```

Adds page `pgno` and stores it in `*page`. The page is clean and all its bytes are zero.

**Returns:** 0, `-EEXIST` if the page is already cached, or `-ENOMEM`. On failure the cache and `*page` are unchanged.

### `lumesql_pcache_del`

```c
void lumesql_pcache_del(struct lumesql_pcache *cache,
                        struct lumesql_page *page);
```

Removes `page` and releases it, even if it is dirty. `page` must be in the cache.

### `lumesql_pcache_next_dirty`

```c
struct lumesql_page *
lumesql_pcache_next_dirty(const struct lumesql_pcache *cache,
                          const struct lumesql_page *prev);
```

Walks the dirty pages, each one once, in no particular order. `prev` is the page returned before, or `NULL` to start.

- `prev` must still be in the cache. Its `dirty` flag may be cleared.
- Do not add or remove pages, or mark pages dirty, during a walk.

**Returns:** the next dirty page, or `NULL` at the end.

**Complexity:** a whole walk visits every cached page, not only the dirty ones.

## Example

Get a page, from the cache or from the file:

```c
struct lumesql_page *page = lumesql_pcache_find(cache, pgno);
int err;

if (page == NULL) {
    err = lumesql_pcache_add(cache, pgno, &page);
    if (err < 0)
        return err;
    err = lumesql_file_read(file, page->data, LUMESQL_PAGE_SIZE,
                            (uint64_t)pgno * LUMESQL_PAGE_SIZE);
    if (err < 0) {
        lumesql_pcache_del(cache, page);
        return err;
    }
}
```

## Implementation

- The table is `qds_chaintbl` from [qds](https://github.com/unsigend/qds), a hash table with separate chaining.
- Each page is one allocation. The table stores a pointer to it, so growing the table does not move pages.
- The key is a pointer to the page's own `pgno`, so keys need no allocation.

## See also

- `test/unit/pcache.c`: the behavior above as tests.
- [Pager](../pager/), [Errors](../errors/).
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.

:::note[Planned]
A size limit with eviction.
:::
