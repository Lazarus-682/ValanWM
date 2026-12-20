#!/bin/sh

set -eu

PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
CONFIG_DIR="$PROJECT_ROOT/tests/valgrind/config"

ESCAPED_ROOT="$(printf '%s' "$PROJECT_ROOT" | sed 's/[\\&|]/\\&/g')"

sed "s|@PROJECT_ROOT@|$ESCAPED_ROOT|g" \
    "$CONFIG_DIR/init.in" > "$CONFIG_DIR/init"

echo "ValanWM test configuration generated."
echo "Project: $PROJECT_ROOT"