#!/usr/bin/env bash
# Compile the complete Arduino library checkout, without staging or build flags.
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

"${command[@]}" compile --fqbn "${FQBN:-arduino:avr:nano:cpu=atmega328}" \
  --warnings all --library "$cli_root" --build-path "$cli_work/build" \
  "$cli_root/tests/arduino/nano_baseline"
