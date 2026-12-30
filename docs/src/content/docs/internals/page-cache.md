---
title: Page cache
description: Pages in memory, found by page number.
sidebar:
  order: 5
---

Defined in `src/pcache.h`.

The pages that are in memory, found by page number. It is part of the [pager](../pager/), its only user. It never touches the file: the pager reads and writes the pages.

<div class="diagram">
<img class="light" src="/diagrams/page-life-light.svg" alt="Life of a page. Add puts it in use. Release makes it unused, clean or dirty. Find puts it in use again. A dirty page becomes clean after a flush. Only an unused, clean page is evicted.">
<img class="dark" src="/diagrams/page-life-dark.svg" alt="Life of a page. Add puts it in use. Release makes it unused, clean or dirty. Find puts it in use again. A dirty page becomes clean after a flush. Only an unused, clean page is evicted.">
</div>

A caller borrows a page with `lumesql_pcache_find` or `lumesql_pcache_add` and gives it back with `lumesql_pcache_release`. While it is borrowed, the page is in use.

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

- The cache owns its pages. The address of a borrowed page does not change. After the release, the pointer must not be used.
- The caller changes only `data` and `dirty`. Set `dirty` while borrowing the page, clear it only with `lumesql_pcache_clean`.
- `max` is a soft limit. If every page is in use or dirty, the cache grows past it.
- Any page number is accepted, including 0. The pager checks the range.
- Do not copy or move the cache struct after `lumesql_pcache_init`: the LRU list points into it.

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

- If the cache then holds more than `max` pages, it evicts unused, clean pages, oldest release first, until it is back at `max` or none is left.

**Returns:** 0, `-EEXIST` if the page is already cached, or `-ENOMEM`. On failure the cache and `*page` are unchanged.

### `lumesql_pcache_release`

```c
void lumesql_pcache_release(struct lumesql_pcache *cache,
                            struct lumesql_page *page);
```

Gives back a borrowed page. It stays in the cache, and is unused after its last release.

### `lumesql_pcache_clean`

```c
void lumesql_pcache_clean(struct lumesql_pcache *cache,
                          struct lumesql_page *page);
```

Marks `page` as equal to the file again. A flush calls it after the sync. `page` must be in the cache, borrowed or not.

- An unused page enters the LRU list as if it had just been released.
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
- The LRU list is a `qds_ilist`: its links are inside the page, so a release never allocates. The last released page is first, eviction takes from the back.
- Dirty pages are not in the list, so eviction never has to skip them.
- The key is a pointer to the page's own `pgno`, so keys need no allocation.

## See also

- `test/unit/pcache.c`: the behavior above as tests.
- [Pager](../pager/), [Errors](../errors/).
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.
