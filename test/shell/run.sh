#!/bin/sh
# lumesql - A minimal SQL database engine in C
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests for the shell: pipe commands in, compare the output. One suite per command.
# Usage: run.sh [-v] <path to lumesql>. -v lists every case, not only the suites.
# Spec: docs/src/content/docs/usage/shell.md.

. "$(dirname "$0")/utest.sh"

if [ "$1" = -v ]; then
    verbose=1
    shift
fi
shell=$1
dir=$(mktemp -d) || exit 1
trap 'rm -rf "$dir"' EXIT

# Run the shell. Input: the commands. Output: without the welcome text and the
# prompts.
run() {
    "$shell" "$@" 2>&1 | sed -e '1,2d' -e 's/^\(lumesql> \)*//' -e '/^$/d'
}

# Status and output of a start that fails.
start() {
    out=$("$shell" "$@" 2>&1 </dev/null)
    echo "$? $out"
}

# A database of 3 pages: header, "hello" and zeros, zeros and a last line.
db=$dir/test.db
{
    printf 'lumesql\000\001\000\000\000\000\020\000\000\003\000\000\000'
    head -c 4076 /dev/zero
    printf 'hello'
    head -c 4091 /dev/zero
    head -c 4080 /dev/zero
    printf '0123456789abcde\377'
} >"$db"
echo "this is not a database" >"$dir/text"

info='page size:  4096
page count: 3'
info_new='page size:  4096
page count: 1'
closed='ERROR: no database is open, use .open <file>'

suite "lumesql [file]"
check "existing file" "$(echo .dbinfo | run "$db")" "$info"
check "new file" "$(echo .dbinfo | run "$dir/new.db")" "$info_new"
check "not a database" "$(start "$dir/text")" \
    "1 lumesql: $dir/text: Not a lumesql database"
check "two files" "$(start a b)" '1 lumesql: usage: lumesql [file]'
end_suite

suite ".help"
check "lists every command" \
    "$(echo .help | run | cut -d' ' -f1 | tr '\n' ' ')" \
    '.help .open .dbinfo .page .exit '
end_suite

suite ".open"
check "existing file" "$(printf '.open %s\n.dbinfo\n' "$db" | run)" "$info"
check "switches the database" \
    "$(printf '.open %s\n.dbinfo\n' "$dir/new.db" | run "$db")" "$info_new"
check "keeps the current one on failure" \
    "$(printf '.open %s\n.dbinfo\n' "$dir/no/x.db" | run "$db")" \
    "ERROR: $dir/no/x.db: No such file or directory
$info"
check "not a database" "$(echo ".open $dir/text" | run)" \
    "ERROR: $dir/text: Not a lumesql database"
end_suite

suite ".dbinfo"
check "page size and count" "$(echo .dbinfo | run "$db")" "$info"
check "no database" "$(echo .dbinfo | run)" "$closed"
end_suite

suite ".page"
check "repeated lines as *" "$(echo '.page 1' | run "$db")" \
    '00000000  68 65 6c 6c 6f 00 00 00  00 00 00 00 00 00 00 00  |hello...........|
00000010  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00001000'
check "last line differs" "$(echo '.page 2' | run "$db")" \
    '00000000  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00000ff0  30 31 32 33 34 35 36 37  38 39 61 62 63 64 65 ff  |0123456789abcde.|
00001000'
check "page 0" "$(echo '.page 0' | run "$db")" \
    'ERROR: page 0 is the file header, use .dbinfo'
check "out of range" "$(echo '.page 3' | run "$db")" \
    'ERROR: no page 3, the page count is 3'
for n in -1 +1 12abc x 4294967297 99999999999999999999999; do
    check "not a number: $n" "$(echo ".page $n" | run "$db")" \
        "ERROR: not a page number: \"$n\""
done
check "no database" "$(echo '.page 1' | run)" "$closed"
end_suite

suite ".exit"
check "stops reading" "$(printf '.exit\n.dbinfo\n' | run "$db")" ''
end_suite

suite "invalid commands"
check "unknown" "$(echo '.foo bar' | run)" 'ERROR: unknown command ".foo"'
check "only a dot" "$(echo . | run)" 'ERROR: unknown command "."'
check "missing argument" "$(echo .page | run "$db")" 'ERROR: usage: .page <n>'
check "extra argument" "$(echo '.exit now' | run)" 'ERROR: usage: .exit'
check "too many arguments" \
    "$(echo .page 1 2 3 4 5 6 7 8 9 a b c d e f g | run)" \
    'ERROR: too many arguments'
end_suite

summary
