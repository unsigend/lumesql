---
title: Page cache
description: Pages in memory, found by page number.
sidebar:
  order: 5
---

Defined in `src/pcache.h`.

The pages that are in memory, found by page number. It is part of the [pager](../pager/), its only user. The cache manages memory, evicts pages when it is full, and never touches the file: the pager reads and writes the pages.

## Synopsis

```c
#define LUMESQL_PAGE_SIZE 4096

struct lumesql_page {
    uint32_t pgno;
    uint32_t refs; /* borrowers */
    bool dirty;
    struct qds_ilist_node lru; /* linked only if unused and clean */
    uint8_t data[LUMESQL_PAGE_SIZE];
};

struct lumesql_pcache {
    struct qds_chaintbl pages; /* &page->pgno to page */
    struct qds_ilist lru;      /* unused clean pages, newest first */
    size_t max;                /* pages to keep, a soft limit */
};
```

- The cache owns its pages. `lumesql_pcache_find` and `lumesql_pcache_add` lend a page to the caller, `lumesql_pcache_release` gives it back.
- A borrowed page is never evicted and its address does not change. After the release, the pointer must not be used.
- `dirty` is the only field the caller changes, besides the bytes in `data`. The others belong to the cache.
- `dirty` means the page differs from the file. A new page is clean. Set it only while borrowing the page, and clear it only with `lumesql_pcache_clean`. A dirty page is never evicted.
- Any page number is accepted, including 0. The pager checks the range.
- Do not copy or move the cache struct after `lumesql_pcache_init`: the LRU list points into it.
- `max` is a soft limit. If every page is borrowed or dirty, the cache grows past it.

## Lifecycle

### `lumesql_pcache_init`

```c
int lumesql_pcache_init(struct lumesql_pcache *cache, size_t max);
```

Sets up an empty cache that keeps up to `max` pages.

**Returns:** 0, or a negative [error code](../errors/). On failure there is nothing to free.

### `lumesql_pcache_free`

```c
void lumesql_pcache_free(struct lumesql_pcache *cache);
```

Frees the cache and all its pages, borrowed ones too. Dirty pages are discarded. The cache can then only be passed to `lumesql_pcache_init`.

## Pages

### `lumesql_pcache_find`

```c
struct lumesql_page *lumesql_pcache_find(struct lumesql_pcache *cache,
                                         uint32_t pgno);
```

Finds page `pgno` and borrows it. Each successful call needs its own `lumesql_pcache_release`.

**Returns:** the page, or `NULL` if it is not cached.

### `lumesql_pcache_add`

```c
int lumesql_pcache_add(struct lumesql_pcache *cache, uint32_t pgno,
                       struct lumesql_page **page);
```

Adds page `pgno`, borrows it and stores it in `*page`. The page is clean and all its bytes are zero.

- If the cache then holds more than `max` pages, it evicts pages that are clean and not borrowed, oldest release first, until it is back at `max` or none is left.

**Returns:** 0, `-EEXIST` if the page is already cached, or `-ENOMEM`. On failure the cache and `*page` are unchanged.

### `lumesql_pcache_release`

```c
void lumesql_pcache_release(struct lumesql_pcache *cache,
                            struct lumesql_page *page);
```

Gives back a borrowed page. `page` must be borrowed.

- The page stays in the cache. After its last release it can be evicted by a later `lumesql_pcache_add`, once it is clean.

### `lumesql_pcache_clean`

```c
void lumesql_pcache_clean(struct lumesql_pcache *cache,
                          struct lumesql_page *page);
```

Marks `page` as equal to the file again. A flush calls it after the sync. `page` must be in the cache, borrowed or not.

- If nobody borrows the page, it can now be evicted, as if it had just been released.
- A clean page is left unchanged.

### `lumesql_pcache_del`

```c
void lumesql_pcache_del(struct lumesql_pcache *cache,
                        struct lumesql_page *page);
```

Removes `page` and frees it, even if it is dirty. It also ends the caller's borrow. `page` must be in the cache, and nobody else may be borrowing it.

### `lumesql_pcache_next_dirty`

```c
struct lumesql_page *
lumesql_pcache_next_dirty(const struct lumesql_pcache *cache,
                          const struct lumesql_page *prev);
```

Walks the dirty pages, each one once, in no particular order. `prev` is the page returned before, or `NULL` to start.

- The returned page is not borrowed. It is valid until the cache changes.
- `prev` must still be in the cache. It may be passed to `lumesql_pcache_clean`.
- Do not add or remove pages, or mark pages dirty, during a walk.

**Returns:** the next dirty page, or `NULL` at the end.

**Complexity:** a whole walk visits every cached page, not only the dirty ones.

## Example

Get a page, from the cache or from the file. The caller releases it when done:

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
- Clean pages that nobody borrows are in the LRU list, a `qds_ilist` whose links are inside the page, so a release never allocates. The last released page is first. Eviction takes pages from the back.
- Dirty pages are not in the list, so eviction never has to skip them. `lumesql_pcache_clean` puts them back.
- The key is a pointer to the page's own `pgno`, so keys need no allocation.

## See also

- `test/unit/pcache.c`: the behavior above as tests.
- [Pager](../pager/), [Errors](../errors/).
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.
