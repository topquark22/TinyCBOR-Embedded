#!/usr/bin/env bash
# Compile the classic Nano profile matrix, reusing a build directory to test cache invalidation.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

cli=${ARDUINO_CLI:-arduino-cli}
cli_root=$root
cli_work=$work
config=${ARDUINO_CLI_CONFIG_FILE:-}
if [[ $(uname -s) == CYGWIN* ]]; then
  if [[ -z ${ARDUINO_CLI:-} ]] && ! command -v "$cli" >/dev/null 2>&1; then
    cli="${ProgramFiles:-C:/Program Files}/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
  fi
  if [[ $cli == */* || $cli == *\\* ]]; then
    cli=$(cygpath -u "$cli")
  fi
  cli_root=$(cygpath -am "$root")
  cli_work=$(cygpath -am "$work")
  if [[ -n $config ]]; then
    config=$(cygpath -am "$config")
  fi
fi

command=("$cli")
if [[ -n $config ]]; then
  command+=(--config-file "$config")
fi

# The Nano's build.extra_flags property is empty in Arduino AVR Boards 1.8.8.
# It is used by both C and C++ recipes, including sketch preprocessing.
fqbn=${FQBN:-arduino:avr:nano:cpu=atmega328}
build() {
  "${command[@]}" compile --fqbn "$fqbn" --library "$cli_root" \
    --build-path "$cli_work/build" --build-property "build.extra_flags=$1" \
    "$cli_root/tests/arduino/configuration"
}
for flags in \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_AUTO' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_FULL' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL -DTINYCBOR_ENABLE_FLOAT32=1' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL -DTINYCBOR_ENABLE_FLOAT16=1 -DTINYCBOR_ENABLE_FLOAT32=1' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL -DTINYCBOR_ENABLE_VALIDATION=1' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=3' \
    '-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL -DTINYCBOR_ENABLE_HEAP=1 -DTINYCBOR_ENABLE_EXTERNAL_IO=1'; do
  echo "Building $flags"
  build "$flags"
done
for pair in FLOAT64 PRETTY STDIO JSON; do
  if build "-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_$pair=1" > "$work/rejected.log" 2>&1; then
    echo "Unexpected successful Nano build: $pair" >&2
    exit 1
  fi
  grep -q "$pair is not supported by this target" "$work/rejected.log"
  echo "PASS: rejected unsupported Nano feature $pair"
done
