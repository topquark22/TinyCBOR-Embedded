#!/usr/bin/env bash
# Conservative call-chain stack bounds for the ATmega328P LTO probe.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cc=${AVR_GCC:-avr-gcc}
cxx=${AVR_GXX:-avr-g++}
objdump=${AVR_OBJDUMP:-avr-objdump}
if [[ $(uname -s) == CYGWIN* ]]; then
  for name in cc cxx objdump; do
    path=${!name}
    if [[ $path == */* || $path == *\\* ]]; then
      printf -v "$name" '%s' "$(cygpath -u "$path")"
    fi
  done
  source_root=$(cygpath -am "$root")
else
  source_root=$root
fi
"$cc" --version | head -1
for profile in 2 1; do
  for depth in ${TINYCBOR_STACK_DEPTHS:-1 4 8}; do
    output="$work/$profile-$depth"
    mkdir -p "$output"
    (
      cd "$output"
      common=(-mmcu=atmega328p -Os -g -flto -ffunction-sections -fdata-sections
        -fstack-usage -DARDUINO=10819 "-DTINYCBOR_PROFILE=$profile"
        "-DTINYCBOR_MAX_RECURSIONS=$depth" -I "$source_root/src")
      for file in "$root"/src/*.c; do
        "$cc" "${common[@]}" -std=gnu11 -c "$source_root/src/$(basename "$file")"
      done
      "$cxx" "${common[@]}" -std=gnu++11 -fno-exceptions -fno-threadsafe-statics \
        -I "$source_root/tests/arduino/mock" -c "$source_root/src/tinycbor.cpp" \
        "$source_root/tests/arduino/stack/probe.cpp"
      "$cxx" "${common[@]}" -save-temps -Wl,--gc-sections ./*.o -lm -o probe.elf
      "$objdump" -d probe.elf > probe.dis
      echo "Profile $profile, recursion budget $depth"
      python3 "$root/tests/arduino/stack/bounds.py" "$depth" probe.dis ./*.ltrans*.su
    )
  done
done
