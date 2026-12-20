#!/bin/bash

set -euo pipefail

cd "$(dirname "$0")/.."

if ! command -v clang-format >/dev/null 2>&1; then
    echo "clang-format saknas."
    exit 1
fi

find src -type f \
    \( -name 'Valan*.cc' -o -name 'Valan*.hh' \) \
    -print0 |
while IFS= read -r -d '' file; do
    echo "Formaterar: $file"
    clang-format -i "$file"
done

echo "Formatering klar."