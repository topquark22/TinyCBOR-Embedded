# Classic Nano compilation baseline

This is a compilation and link smoke test of the upstream v7.1 C core on
the classic Arduino Nano (ATmega328P). It is **not** an installable minimal
Arduino library profile, and it does not implement the proposed public
options in [../../design/CONFIGURATION.md](../../design/CONFIGURATION.md).

## Directly installed Arduino package

The subsequent packaging milestone makes the full repository checkout
installable as an Arduino source library. It retains all upstream and
original port sources, but conditionally excludes optional translation units
from the current core-only Arduino build. The original staged baseline
described below remains a separate regression test.

Install the checkout in the sketchbook's libraries/TinyCBOR directory,
without a duplicate TinyCBOR installation. Open nano_baseline.ino in the
Arduino IDE, select the classic Nano, and compile without extra flags.
Use the <cbor.h> API; the old C++ convenience wrappers and optional APIs
are pending further porting. The LED test additionally verifies that the
packed version is 7.1, numeric floating-point encoding is rejected without
writing output, and received floating-point items can be skipped safely.

Alternatively, compile against the entire checkout from the repository root:

```sh
bash tests/arduino/compile-packaged.sh
```

The runner supports ARDUINO_CLI, ARDUINO_CLI_CONFIG_FILE and FQBN overrides,
including Cygwin path conversion for native Windows Arduino CLI. It does
not stage source files or apply custom compiler flags.

The host C compiler can exercise the packaged code (including rejection of
truncated floating-point data) using:

```sh
bash tests/arduino/test-packaged-native.sh
```

Results with Arduino CLI 1.6.1, Arduino AVR Boards 1.8.8 and the classic Nano
(arduino:avr:nano:cpu=atmega328), with both libraries installed normally in a
temporary sketchbook and no build-property overrides:

| Sketch | Flash | Static SRAM |
| --- | ---: | ---: |
| TinyCBOR nano_baseline (including the packaged-mode float checks) | 6,154 / 30,720 bytes | 47 / 2,048 bytes |
| PinBridge examples/minimal (0.0.2) | 17,762 / 30,720 bytes | 847 / 2,048 bytes |

The TinyCBOR smoke sketch's linked ELF contains no defined allocator or
optional JSON/pretty-print/FILE-stream symbols in the inspected list. The
PinBridge ELF does contain malloc and free symbols; their presence alone
does not establish runtime allocation. The host packaged-core runtime test
passed. AVR compilation/linking passed, but the physical Nano LED test,
stack usage and other board targets have not been tested. A host C build
with the native generated-header layout and optional modules also passed;
CMake itself was not run.

## Reproduce the build

Install Arduino CLI and the Arduino AVR Boards platform. The exact version
used for the initial baseline was 1.8.8:

```sh
arduino-cli core install arduino:avr@1.8.8
bash tests/arduino/compile-nano-baseline.sh
```

Run the script from a checkout of this repository using Bash and standard
shell utilities. The script uses arduino-cli on PATH by default; optionally
set ARDUINO_CLI to its executable path and ARDUINO_CLI_CONFIG_FILE to an
existing CLI configuration file. The initial test was performed on Linux.

The script stages the selected sources, LICENSE, temporary library metadata,
generated version/export headers and a test-only upstream cbor_cfg.h in a
temporary library. It compiles only the buffer-based encoder/parser core,
including the checked container-close helper and error strings. It deliberately
does not compile the existing Arduino C++ wrapper, JSON, pretty-printing,
heap-based string duplication, extended validation or half-float modules.
The upstream CBOR_EXTERNAL_CFG, CBOR_NO_FLOATING_POINT, CBOR_NO_PRETTY_API,
CBOR_NO_VALIDATION_API and CBOR_PARSER_MAX_RECURSIONS hooks are used to establish
a test baseline without introducing the new configuration system.

The temporary recursion limit of 8 is provisional; the test does not establish
a safe worst-case stack depth. Disabling the upstream numerical floating-point
helpers does not by itself remove or make safe every raw floating-point API,
so the baseline sketch deliberately uses no floating-point operations.

The temporary library and build directory are removed on exit. The real src/
tree and library.properties are left untouched.

## Smoke sketch

The sketch encodes a four-element CBOR array containing a 64-bit unsigned
integer, a negative integer, a boolean and a text string into a 64-byte
caller-owned buffer. It compares the encoded bytes with a known CBOR vector,
checks the basic validation result, decodes the values and verifies complete
consumption of the data. On hardware the built-in LED will be lit on success
and off on failure. No upload or hardware execution is performed by the
build script.

## Initial build results

Source baseline: [merge commit 40ac030](https://github.com/topquark22/tinycbor/commit/40ac03025797699c6ddfc1fc540bf3f900a8fcbb)
(TinyCBOR v7.1). No source changes were needed to compile the selected C core.

| Item | Result |
| --- | --- |
| Arduino CLI | 1.6.1 |
| Arduino AVR Boards | 1.8.8 |
| AVR GCC | 7.3.0 (Arduino package 7.3.0-atmel3.6.1-arduino7) |
| Board FQBN | arduino:avr:nano:cpu=atmega328 |
| Compilation and link | Passed (two clean builds) |
| Flash | 5,832 / 30,720 bytes |
| Static SRAM (.data + .bss) | 29 / 2,048 bytes |
| .data / .bss | 20 / 9 bytes |
| Physical Nano execution | Not performed |

Both builds produced only unused-parameter warnings in the Arduino core's
new.cpp, with no warnings from TinyCBOR. The linked ELF was also inspected
with avr-nm; no defined allocator symbols (malloc, calloc, realloc, free),
FILE/memory-stream output functions or optional TinyCBOR conversion/validation
symbols were found in the inspected symbol list. This is evidence for this
particular build, not a guarantee for arbitrary applications or profiles.

Flash and static SRAM include the Arduino core and the smoke sketch, rather
than measuring the library in isolation. The 64-byte local buffer, call stack
and worst-case recursion are not included in static SRAM. Stack usage remains
unmeasured. The successful compile and link do not establish runtime
correctness; hardware execution and fuller regression testing remain pending.

The next step is to provide the genuine Arduino library packaging and shared
build-time configuration mechanisms so MINIMAL can be selected without staging
a temporary source subset.
