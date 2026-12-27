#!/usr/bin/env bash
# Compile the upstream buffer-based C core for a classic Arduino Nano.
# This stages a temporary library; it does not configure the installed port.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
library="$work/TinyCBOR"
mkdir -p "$library/src"

# Only the core C translation units are compiled. Do not copy the wrappers,
# diagnostics, allocation helpers, extended validation or float conversions.
for file in cborencoder.c cborencoder_close_container_checked.c \
    cborerrorstrings.c cborparser.c \
    cbor.h cborinternal_p.h cborinternalmacros_p.h compilersupport_p.h; do
  cp "$root/src/$file" "$library/src/"
done
cp "$root/LICENSE" "$library/"
cp "$root/src/tinycbor-export.h.in" "$library/src/tinycbor-export.h"
# The release tag is v7.1; its CMake project version still says 7.0.
sed -e 's/@PROJECT_VERSION_MAJOR@/7/g' \
    -e 's/@PROJECT_VERSION_MINOR@/1/g' \
    "$root/src/tinycbor-version.h.in" > "$library/src/tinycbor-version.h"

cat > "$library/library.properties" <<'EOF'
name=TinyCBOR
version=7.1.0
author=Intel Corporation, TOKITA Hiroshi
maintainer=TinyCBOR contributors
sentence=Temporary Nano core compilation baseline.
paragraph=Upstream TinyCBOR buffer-based C encoder and parser.
category=Data Processing
url=https://github.com/topquark22/tinycbor
architectures=avr
includes=cbor.h
EOF

# Use existing upstream configuration hooks only. This is a test fixture,
# not the proposed public Arduino configuration system.
cat > "$library/src/cbor_cfg.h" <<'EOF'
#ifndef CBOR_CFG_H
#define CBOR_CFG_H
#define CBOR_NO_FLOATING_POINT 1
#define CBOR_NO_PRETTY_API 1
#define CBOR_NO_VALIDATION_API 1
#define CBOR_PARSER_MAX_RECURSIONS 8
#endif
EOF

cli=("${ARDUINO_CLI:-arduino-cli}")
if [[ -n "${ARDUINO_CLI_CONFIG_FILE:-}" ]]; then
  cli+=(--config-file "$ARDUINO_CLI_CONFIG_FILE")
fi

# On Arduino AVR Boards the build.extra_flags property is empty for this
# Nano target and is used by both the C and C++ compilation recipes.
"${cli[@]}" compile --fqbn arduino:avr:nano:cpu=atmega328 \
  --warnings all --library "$library" --build-path "$work/build" \
  --build-property build.extra_flags=-DCBOR_EXTERNAL_CFG \
  --build-property compiler.c.extra_flags=-Werror=implicit-function-declaration \
  "$root/tests/arduino/nano_baseline"
