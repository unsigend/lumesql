---
title: Shell
description: The lumesql interactive shell.
sidebar:
  order: 1
---

The shell is a command-line program for running SQL against a database file.

```sh
lumesql [file]
```

Opens `file`, or starts without a database. A missing file is created. If it cannot be opened, the shell prints the error and exits with status 1.

A line that starts with a dot is a command. The shell also reads commands from a pipe:

```sh
echo .dbinfo | lumesql test.db
```

## Commands

| Command | Description |
|---|---|
| `.help` | List the commands. |
| `.open <file>` | Switch to another database, created if it is missing. If that fails, the current one stays open. |
| `.dbinfo` | Show the page size and the page count, which includes the header page. |
| `.page <n>` | Show the bytes of page `n`, from 1 up. |
| `.exit` | Leave the shell. The end of the input does the same. |

- Words are separated by spaces, so a path cannot contain any.
- A failed command prints a line starting with `ERROR:`, and the shell goes on.

## Page dump

```
lumesql> .page 1
00000000  68 65 6c 6c 6f 00 00 00  00 00 00 00 00 00 00 00  |hello...........|
00000010  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00001000
```

Each line shows the offset in the page, 16 bytes in hex, and the same bytes as text. A `*` stands for lines equal to the one before. The last line is the page size.

:::note[Planned]
SQL statements and output modes.
:::
