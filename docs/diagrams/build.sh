#!/bin/sh
# Build the docs diagrams: TikZ -> PDF (tectonic) -> SVG (pdftocairo), in a light
# and a dark version, into docs/public/diagrams/. Commit the SVGs: CI has no LaTeX.
# Usage: build.sh [names...]. Needs: brew install tectonic poppler
set -e
cd "$(dirname "$0")"
out=../public/diagrams
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$out"
[ $# -gt 0 ] || set -- layers pager page-life file-format
cp ./*.tex "$tmp"
for f in "$@"; do
    printf '\\input{%s.tex}\n' "$f" >"$tmp/$f-light.tex"
    printf '\\def\\darkmode{1}\\input{%s.tex}\n' "$f" >"$tmp/$f-dark.tex"
    for v in light dark; do
        tectonic -X compile "$tmp/$f-$v.tex" >/dev/null 2>"$tmp/log" ||
            { cat "$tmp/log"; exit 1; }
        pdftocairo -svg "$tmp/$f-$v.pdf" "$out/$f-$v.svg"
    done
done
