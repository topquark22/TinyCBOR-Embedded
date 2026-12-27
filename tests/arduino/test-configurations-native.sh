#!/usr/bin/env bash
# Run Arduino configuration tests using the Linux hosted C/C++ capability backend.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cc=${CC:-cc}
cxx=${CXX:-c++}
common=(-DARDUINO=10819 -DTINYCBOR_CONFIG_TEST_HOST=1 -I "$root/src")

matrix=(
  '-DTINYCBOR_PROFILE=0'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_MAX_RECURSIONS=3'
  '-DTINYCBOR_PROFILE=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT32=1 -DTINYCBOR_ENABLE_VALIDATION=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT64=1 -DTINYCBOR_ENABLE_VALIDATION=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_HEAP=1 -DTINYCBOR_ENABLE_EXTERNAL_IO=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_PRETTY=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_PRETTY=1 -DTINYCBOR_ENABLE_STDIO=1 -DTINYCBOR_ENABLE_JSON=1 -DTINYCBOR_ENABLE_HEAP=1'
  '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT32=1 -DTINYCBOR_ENABLE_PRETTY=1 -DTINYCBOR_ENABLE_STDIO=1 -DTINYCBOR_ENABLE_JSON=1 -DTINYCBOR_ENABLE_HEAP=1'
)
for configuration in "${matrix[@]}"; do
  read -r -a flags <<< "$configuration"
  "$cc" -std=c99 -Werror=implicit-function-declaration "${common[@]}" "${flags[@]}" \
    "$root/tests/arduino/configuration.c" "$root"/src/*.c -lm -o "$work/test"
  "$work/test"
  echo "PASS: $configuration"
done

for configuration in '-DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=3' '-DTINYCBOR_PROFILE=1'; do
  read -r -a flags <<< "$configuration"
  for file in "$root"/src/*.c; do
    "$cc" -std=c99 "${common[@]}" "${flags[@]}" -c "$file" -o "$work/$(basename "$file").o"
  done
  "$cxx" -std=c++11 "${common[@]}" "${flags[@]}" -I "$root/tests/arduino/mock" \
    "$root/tests/arduino/configuration.cpp" "$root/src/tinycbor.cpp" "$work"/*.o -lm -o "$work/test"
  "$work/test"
  echo "PASS: C++ wrappers ($configuration)"
done

cat > "$work/probe.c" <<'PROBE'
#include <cbor.h>
int main(void) { return 0; }
PROBE

negative=(
  '-DTINYCBOR_PROFILE=99'
  '-DTINYCBOR_ENABLE_FLOAT32=2'
  '-DTINYCBOR_ENABLE_FLOAT32=unknown'
  '-DTINYCBOR_MAX_RECURSIONS=0'
  '-DTINYCBOR_MAX_RECURSIONS=1025'
  '-DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=0'
  '-DTINYCBOR_ENABLE_FLOAT16=1 -DTINYCBOR_ENABLE_FLOAT32=0'
  '-DTINYCBOR_ENABLE_STDIO=1 -DTINYCBOR_ENABLE_PRETTY=0'
  '-DTINYCBOR_ENABLE_JSON=1 -DTINYCBOR_ENABLE_HEAP=0'
  '-DCBOR_NO_FLOATING_POINT=1'
  '-DTINYCBOR_CAP_FLOAT64=1'
  '-DTINYCBOR_EFFECTIVE_PROFILE=1'
  '-DCBOR_EXTERNAL_CFG -DTINYCBOR_PROFILE=2'
)
for configuration in "${negative[@]}"; do
  read -r -a flags <<< "$configuration"
  if "$cc" -std=c99 "${common[@]}" -DTINYCBOR_PROFILE=2 "${flags[@]}" -c "$work/probe.c" -o "$work/probe.o" 2>"$work/error"; then
    echo "Unexpected successful build: $configuration" >&2
    exit 1
  fi
  echo "PASS: rejected $configuration"
done

# Build-wide overrides take precedence over a project-owned configuration.
cat > "$work/local.h" <<'LOCAL'
#ifndef TINYCBOR_PROFILE
#define TINYCBOR_PROFILE TINYCBOR_PROFILE_FULL
#endif
#ifndef TINYCBOR_ENABLE_FLOAT32
#define TINYCBOR_ENABLE_FLOAT32 1
#endif
#ifndef TINYCBOR_MAX_RECURSIONS
#define TINYCBOR_MAX_RECURSIONS 3
#endif
LOCAL
cat > "$work/local-probe.c" <<'LOCALPROBE'
#include <cbor.h>
#if TINYCBOR_EFFECTIVE_PROFILE != TINYCBOR_PROFILE_MINIMAL || TINYCBOR_ENABLE_FLOAT32 || TINYCBOR_MAX_RECURSIONS != 3
#error Unexpected precedence
#endif
LOCALPROBE
"$cc" -std=c99 "${common[@]}" -I "$work" '-DTINYCBOR_CONFIG_HEADER="local.h"' \
  -DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT32=0 -c "$work/local-probe.c" -o "$work/probe.o"
echo "PASS: project-owned configuration and build-wide precedence"
# Also exercise the shipped per-installation header without modifying the checkout.
cp -a "$root/src" "$work/local-src"
cp "$work/local.h" "$work/local-src/tinycbor_user_config.h"
"$cc" -std=c99 -DARDUINO=10819 -DTINYCBOR_CONFIG_TEST_HOST=1 -I "$work/local-src" \
  -DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT32=0 -c "$work/local-probe.c" -o "$work/probe.o"
echo "PASS: installation-local configuration and build-wide precedence"
cat > "$work/conflict.h" <<'CONFLICT'
#undef TINYCBOR_ENABLE_FLOAT32
#define TINYCBOR_ENABLE_FLOAT32 1
CONFLICT
if "$cc" -std=c99 "${common[@]}" -I "$work" '-DTINYCBOR_CONFIG_HEADER="conflict.h"' \
    -DTINYCBOR_PROFILE=2 -DTINYCBOR_ENABLE_FLOAT32=0 -c "$work/probe.c" -o "$work/probe.o" 2>"$work/error"; then
  echo "Conflicting user override compiled" >&2
  exit 1
fi
echo "PASS: conflicting override rejected"

# Disabled APIs must be undeclared. This also checks the types are present
# for safe structure/float inspection while their optional operations are not.
for function in cbor_encode_float cbor_encode_double cbor_encode_half_float cbor_value_dup_text_string \
    cbor_encoder_init_writer cbor_parser_init_reader cbor_value_validate cbor_value_to_pretty_stream cbor_value_to_json; do
  printf '#include <cbor.h>\n#include <cborjson.h>\nvoid probe(void) { (void)&%s; }\n' "$function" > "$work/disabled.c"
  if "$cc" -std=c99 "${common[@]}" -DTINYCBOR_PROFILE=2 -c "$work/disabled.c" -o "$work/probe.o" 2>"$work/error"; then
    echo "Unexpected enabled API: $function" >&2
    exit 1
  fi
done
echo "PASS: disabled API declarations absent"

# The link identity must survive compiler LTO and linker garbage collection.
linkflags=(-flto -ffunction-sections -fdata-sections)
"$cc" -std=c99 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
  -c "$root/src/cborencoder.c" -o "$work/encoder.o"
cat > "$work/consumer.c" <<'CONSUMER'
#include <cbor.h>
int main(void) {
  CborEncoder e;
  uint8_t b[8];
  cbor_encoder_init(&e,b,sizeof(b),0);
  return cbor_encode_uint(&e,42);
}
CONSUMER
"$cc" -std=c99 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
  "$work/consumer.c" "$work/encoder.o" -Wl,--gc-sections -o "$work/test"
"$work/test"
for flag in '-DTINYCBOR_ENABLE_FLOAT32=1' '-DTINYCBOR_MAX_RECURSIONS=3'; do
  if "$cc" -std=c99 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 "$flag" \
      "$work/consumer.c" "$work/encoder.o" -Wl,--gc-sections -o "$work/test" 2>"$work/error"; then
    echo "Mismatched configuration linked: $flag" >&2
    exit 1
  fi
  grep -q 'cbor_encoder_init_tc_' "$work/error"
done
echo "PASS: feature and recursion mismatch rejected with LTO/GC"

# Wrapper object identity includes the depth, even if only the global
# convenience object is referenced.
for file in "$root"/src/*.c; do
  "$cc" -std=c99 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
    -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=3 -c "$file" -o "$work/$(basename "$file").o"
done
"$cxx" -std=c++11 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
  -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=3 -I "$root/tests/arduino/mock" \
  -c "$root/src/tinycbor.cpp" -o "$work/wrapper.o"
cat > "$work/consumer.cpp" <<'CONSUMER'
#include <tinycbor.h>
int main() { TinyCBOR.init(); }
CONSUMER
"$cxx" -std=c++11 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
  -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=3 "$work/consumer.cpp" \
  "$work/wrapper.o" "$work"/*.c.o -Wl,--gc-sections -o "$work/test"
"$work/test"
if "$cxx" -std=c++11 "${common[@]}" "${linkflags[@]}" -DTINYCBOR_PROFILE=2 \
    -DTINYCBOR_ENABLE_CPP_WRAPPERS=1 -DTINYCBOR_MAXDEPTH=4 "$work/consumer.cpp" \
    "$work/wrapper.o" "$work"/*.c.o -Wl,--gc-sections -o "$work/test" 2>"$work/error"; then
  echo "Mismatched wrapper depth linked" >&2
  exit 1
fi
grep -q 'TinyCBOR_tc_' "$work/error"
echo "PASS: wrapper depth mismatch rejected with LTO/GC"
