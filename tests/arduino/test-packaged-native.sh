#!/usr/bin/env bash
# Exercise the Arduino packaging on the native C toolchain.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

"${CC:-cc}" -std=c99 -DARDUINO=10819 -Werror=implicit-function-declaration \
  -I "$root/src" "$root/tests/arduino/packaged_core.c" \
  "$root"/src/*.c -o "$work/packaged_core"
"$work/packaged_core"
echo "PASS: packaged Arduino core"
