#!/usr/bin/env python3
# Count lines per module with cloc. Usage: linecount.py [dir ...]

import json
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODULES = ("include", "src")
EXTS = "cpp,hpp,h"


def panic(msg):
    sys.stderr.write("panic: %s\n" % msg)
    sys.exit(1)


def cloc_sum(path):
    proc = subprocess.run(
        ["cloc", "--json", "--quiet", "--include-ext=" + EXTS, path],
        capture_output=True, text=True)
    if proc.returncode != 0:
        panic(proc.stderr.strip() or proc.stdout.strip() or "cloc failed")
    try:
        data = json.loads(proc.stdout or "{}")
    except json.JSONDecodeError:
        data = {}
    total = data.get("SUM") or {}
    return tuple(int(total.get(k, 0)) for k in ("nFiles", "blank", "comment", "code"))


def print_table(rows):
    head = "{:<19} {:>14} {:>14} {:>14} {:>14}"
    row = "{:<27} {:>6} {:>14} {:>14} {:>14}"
    bar = "-" * 79

    total = [0, 0, 0, 0]
    print(bar)
    print(head.format("Module", "files", "blank", "comment", "code"))
    print(bar)
    for name, *counts in rows:
        print(row.format(name, *counts))
        total = [a + b for a, b in zip(total, counts)]
    print(bar)
    print(head.format("SUM:", *total))
    print(bar)


def main(argv):
    if shutil.which("cloc") is None:
        panic("cloc is not installed")
    rows = []
    for name in argv[1:] or MODULES:
        path = name if os.path.isabs(name) else os.path.join(ROOT, name)
        if os.path.isdir(path):
            rows.append((os.path.basename(path.rstrip(os.sep)),) + cloc_sum(path))
    print_table(rows)


if __name__ == "__main__":
    main(sys.argv)
