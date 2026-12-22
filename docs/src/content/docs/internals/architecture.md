---
title: Architecture
description: How the engine is organized into layers.
sidebar:
  order: 1
---

lumesql follows the layered design of SQLite. A SQL statement passes from the front end, which compiles it, to the back end, which runs it against the database file.

| Layer | Role |
|---|---|
| [SQL compiler](../compiler/) | Turns SQL text into a program for the virtual machine. |
| [Virtual machine](../vm/) | Runs the compiled program. |
| [B-tree](../btree/) | Stores tables and indexes as trees of pages. |
| [Pager](../pager/) | Reads, caches and writes fixed-size pages. Handles transactions. |
| [OS interface](../os-interface/) | File access and locking. |

:::note[Planned]
A diagram of the layers and the path of a query through them.
:::
