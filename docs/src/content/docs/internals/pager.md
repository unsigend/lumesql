---
title: Pager
description: Numbered pages, cached in memory.
sidebar:
  order: 4
---

Defined in `src/pager.h`.

The pager splits the database file into fixed-size pages and keeps the used ones in memory. The [B-tree](../btree/) asks for pages by number and never sees the file. The pager reads and writes it through the [OS interface](../os-interface/).

## Synopsis

```c
struct lumesql_pager {
    struct lumesql_file file;
    struct lumesql_pcache cache;
    uint32_t npages; /* including page 0 */
};
```

- The caller allocates the struct and must not copy or move it while it is open: the [page cache](../page-cache/) points into it.
- The fields belong to the pager. The caller may read `npages`: the valid page numbers are 1 to `npages - 1`.
- `struct lumesql_page` is described in [Page cache](../page-cache/#synopsis).

## Pages

- A page is 4096 bytes. Page `n` starts at byte `n * 4096`.
- Page 0 holds the [file header](../file-format/#header) and belongs to the pager. Other layers use pages from 1 up, so they can use 0 to mean "no page".
- A new page is added at the end of the database. All its bytes are zero.

## Opening

- A new or empty file is a new database with a page count of 1. Nothing is written until the first flush.
- The magic, format version and page size must match, or the file is not a lumesql database. Neither is a file that is not empty but shorter than a page.
- The page count must be at least 1, and the file must hold that many pages, or the database is corrupt.
- Extra bytes after the last page are ignored.

## Cache

- The [page cache](../page-cache/) maps a page number to a page in memory, which holds the bytes and a `dirty` flag.
- A page is read from the file on first use, and kept only if the read succeeds.
- Two users of the same page share its bytes.
- A page in use is never evicted, and its address does not change.
- Changed pages stay in memory until a flush. Only unused, unchanged pages are evicted.
- The cache keeps up to 500 pages (2 MB), more if they are in use or changed.

## Saving

A flush writes every changed page, then the file header, then syncs the file. Pages are marked unchanged only after the sync succeeds, so a failed flush can be repeated.

- Nothing else writes to the file. Closing the pager without a flush loses the changes.
- A flush is not atomic: a crash can leave some pages old and some new.

## Lifecycle

### `lumesql_pager_open`

```c
int lumesql_pager_open(struct lumesql_pager *pager, const char *path);
```

Opens the database at `path`. The file is created if it is missing.

**Returns:** 0, or a negative [error code](../errors/).

**Errors:** nothing is left open.
- `-LUMESQL_ENOTDB`: not a lumesql database, or an unsupported format version or page size.
- `-LUMESQL_ECORRUPT`: the page count is 0, or the file is shorter than the page count says.
- `-ENOMEM`, or the errno of a failed system call.

### `lumesql_pager_close`

```c
void lumesql_pager_close(struct lumesql_pager *pager);
```

Closes the file and frees all pages, borrowed ones too. Changes since the last flush are lost.

## Pages in use

### `lumesql_pager_get`

```c
int lumesql_pager_get(struct lumesql_pager *pager, uint32_t pgno,
                      struct lumesql_page **page);
```

Borrows page `pgno` and stores it in `*page`. It is read from the file if it is not in memory. Each successful call needs its own `lumesql_pager_release`.

**Returns:** 0, or a negative error code.

**Errors:** `*page` is unchanged, and the page is not kept in memory.
- `-LUMESQL_ECORRUPT`: `pgno` is 0, or not less than `npages`.
- `-LUMESQL_ESHORTREAD`: the file ends before the page does.
- `-ENOMEM`, or the errno of a failed read.

### `lumesql_pager_alloc`

```c
int lumesql_pager_alloc(struct lumesql_pager *pager,
                        struct lumesql_page **page);
```

Adds a page at the end of the database, borrows it and stores it in `*page`. Its number is `(*page)->pgno`. All its bytes are zero and it is already marked as changed.

**Returns:** 0, or a negative error code.

**Errors:** `*page` and `npages` are unchanged.
- `-LUMESQL_EFULL`: `npages` is already `UINT32_MAX`.
- `-ENOMEM`.

### `lumesql_pager_release`

```c
void lumesql_pager_release(struct lumesql_pager *pager,
                           struct lumesql_page *page);
```

Gives back a borrowed page. The pointer must not be used afterwards.

## Changing pages

### `lumesql_pager_mark_dirty`

```c
int lumesql_pager_mark_dirty(struct lumesql_pager *pager,
                             struct lumesql_page *page);
```

Marks a borrowed page as changed, so the next flush writes it. Call it before changing `page->data`: atomic commit will save the old bytes here.

**Returns:** 0. Check it anyway, a later version can fail. Then the page must not be changed.

### `lumesql_pager_flush`

```c
int lumesql_pager_flush(struct lumesql_pager *pager);
```

Writes all changes to the file and syncs it, as described in [Saving](#saving). Borrowed pages stay borrowed.

**Returns:** 0, or a negative error code.

**Errors:** the errno of a failed write or sync. The pages are still marked as changed. The file may hold some of the changes.

## Example

Change one page and save it:

```c
struct lumesql_page *page;
int err;

err = lumesql_pager_get(pager, pgno, &page);
if (err < 0)
    return err;

err = lumesql_pager_mark_dirty(pager, page);
if (err == 0)
    lumesql_write_u32(page->data, 42);
lumesql_pager_release(pager, page);
if (err < 0)
    return err;

return lumesql_pager_flush(pager);
```

## See also

- `test/unit/pager.c`: the behavior above as tests.
- [Page cache](../page-cache/), [File format](../file-format/), [Errors](../errors/).
- SQLite, [Database File Format](https://sqlite.org/fileformat2.html). lumesql uses its own format.
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.

:::note[Planned]
Journaling and recovery.
:::
