---
title: File format
description: The on-disk layout of a lumesql database file.
sidebar:
  order: 3
---

A database is one file, divided into pages of 4096 bytes. Page `n` starts at byte `n * 4096`. Page 0 holds the file header, all other pages hold data. The [pager](../pager/) reads and writes them.

Integers are unsigned and [little-endian](../endian/). The format may change without notice before v1.0.

## Header

| Offset | Size | Field |
|---|---|---|
| 0 | 8 | Magic: `lumesql` and a zero byte |
| 8 | 4 | Format version: 1 |
| 12 | 4 | Page size: 4096 |
| 16 | 4 | Page count, including page 0 |
| 20 | 4076 | Reserved, zero |

:::note[Planned]
Page types, cell layout and record encoding.
:::
