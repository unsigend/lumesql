---
title: Byte order
description: Reading and writing integers in a page.
sidebar:
  order: 10
---

Integers in the [database file](../file-format/) are little-endian on every machine. Every layer that stores integers in a page converts between those bytes and an integer.

- The bytes in a page need no alignment, so a page is never read through an integer pointer.
- On little-endian machines the conversion is a plain copy. Big-endian machines also swap the bytes.

## See also

- [File format](../file-format/).

:::note[Planned]
The conversion functions.
:::
