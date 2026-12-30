---
title: Pager
description: Numbered pages, cached in memory.
sidebar:
  order: 4
---

The pager splits the database file into fixed-size pages and keeps the used ones in memory. The [B-tree](../btree/) asks for pages by number and never sees the file. The pager reads and writes it through the [OS interface](../os-interface/).

## Pages

- A page is 4096 bytes. Page `n` starts at byte `n * 4096`.
- Page 0 holds the [file header](../file-format/#header) and belongs to the pager. Other layers use pages from 1 up, so they can use 0 to mean "no page".
- A new page is added at the end of the database. All its bytes are zero.

## Opening

- A new or empty file is a new database with a page count of 1. Nothing is written until the first flush.
- The magic, format version and page size must match, or the file is not a lumesql database.
- The page count must be at least 1, and the file must hold that many pages, or the database is corrupt.
- Extra bytes after the last page are ignored.

## Cache

- The [page cache](../page-cache/) maps a page number to a page in memory, which holds the bytes and a `dirty` flag.
- A page is read from the file on first use, and kept only if the read succeeds.
- Two users of the same page share its bytes.
- A page in use is never evicted, and its address does not change.
- Changed pages stay in memory until a flush. Only unused, unchanged pages are evicted.

## Saving

A flush writes every changed page, then the file header, then syncs the file. Pages are marked unchanged only after the sync succeeds, so a failed flush can be repeated.

- Nothing else writes to the file. Closing the pager without a flush loses the changes.
- A flush is not atomic: a crash can leave some pages old and some new.

## See also

- [Page cache](../page-cache/), [File format](../file-format/), [Errors](../errors/).
- SQLite, [Database File Format](https://sqlite.org/fileformat2.html). lumesql uses its own format.
- Sibsankar Haldar, *SQLite Database System Design and Implementation*, chapter 5.

:::note[Planned]
The functions, journaling and recovery.
:::
