#!/usr/bin/env bash

set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "usage: $0 PRGFILE" >&2
    exit 1
fi

PRGFILE="$1"

MD5SUMFILE="${PRGFILE}.md5"

echo "=== appending md5 to $PRGFILE..."

echo -en $(md5sum -b "$PRGFILE" | cut -d' ' -f1 | sed 's/../\\x&/g') > "$MD5SUMFILE"
cat "$PRGFILE" "$MD5SUMFILE" > "${PRGFILE}.concat"
mv "${PRGFILE}.concat" "$PRGFILE"
