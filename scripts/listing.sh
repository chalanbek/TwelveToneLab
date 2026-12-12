#!/usr/bin/env bash

DIR="$(cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && cd .. && pwd)"
cd "$DIR"
cd src

find . -type f | while read file; do
    echo "=== $file ==="
    cat "$file"
    echo
    echo
done > ../listing.txt