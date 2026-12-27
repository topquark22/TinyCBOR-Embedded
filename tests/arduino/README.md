# Classic Nano compilation baseline

Arduino package: TinyCBOR-Embedded 1.0.0

This document records the original staged compilation and link smoke test of
the upstream v7.1 C core on the classic Arduino Nano (ATmega328P), followed
by the directly installed package and configurable profile tests. The
original staged test remains separate from the configurable installed
library documented in [../../design/CONFIGURATION.md](../../design/CONFIGURATION.md).

## Directly installed Arduino package

The subsequent packaging milestone makes the full repository checkout
installable as an Arduino source library. It retains all upstream and
original port sources, but conditionally excludes optional translation units
according to the selected Arduino configuration. The original staged baseline
described below remains a separate regression test. Its temporary TinyCBOR
library metadata uses version 7.1.0 to identify the upstream C core, not the
TinyCBOR-Embedded distribution.

Install the checkout in the sketchbook's libraries/TinyCBOR-Embedded directory,
without a duplicate TinyCBOR installation. Open nano_baseline.ino in the
Arduino IDE, select the classic Nano, and compile without extra flags.
Use the <cbor.h> API with default AUTO (MINIMAL on the Nano). The optional
C++ convenience wrappers and other features can be enabled in the shared
configuration. The default LED test additionally verifies that the
packed upstream API version is 7.1 (independent of Arduino package version
1.0.0), numeric floating-point encoding is rejected without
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

Historical results before configurable profiles, with Arduino CLI 1.6.1,
Arduino AVR Boards 1.8.8 and the classic Nano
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

## Configurable profile tests

Run the full checkout on the classic Nano with the AVR Boards 1.8.8 core:

```sh
bash tests/arduino/compile-configurations.sh
```

This compiles AUTO, FULL, MINIMAL, individual floating-point, validation,
wrapper and heap/external-I/O combinations, intentionally reusing a build
directory to check that changing build-wide options rebuilds the library.
Negative builds verify unsupported FLOAT64, PRETTY, STDIO and JSON on AVR.
ARDUINO_CLI, ARDUINO_CLI_CONFIG_FILE and FQBN overrides work as in the
packaging runner, with Cygwin path conversion. The sketch's LED checks
have not been run on hardware.

On Linux with GCC/G++, run:

```sh
bash tests/arduino/test-configurations-native.sh
```

This runs all three profiles in the explicit hosted test backend, independent
float-format combinations, all 65,536 binary16 encodings, recursion limits,
heap/external I/O, extended validation, PRETTY/STDIO/JSON, and fixed-depth
C++ wrappers. It also checks invalid options, absent API declarations,
project and installation-local precedence, and feature/recursion/wrapper
depth mismatch rejection with LTO and linker garbage collection. A separate
AVR GCC 7.3.0 LTO link test also rejected a mismatched consumer. The native
non-Arduino C build was checked with separate generated headers and native
float/JSON operations; CMake and the full upstream suite were not run.

Current results with Arduino CLI 1.6.1 and Arduino AVR Boards 1.8.8:

| Sketch / configuration | Flash | Static SRAM |
| --- | ---: | ---: |
| TinyCBOR nano_baseline (AUTO/MINIMAL) | 5,390 / 30,720 bytes | 47 / 2,048 bytes |
| PinBridge examples/minimal 0.0.2 (AUTO and explicit MINIMAL) | 17,100 / 30,720 bytes | 847 / 2,048 bytes |
| Configuration smoke sketch (FULL) | 10,028 / 30,720 bytes | 141 / 2,048 bytes |

The default smoke ELF inspection found no defined allocator, floating-point
conversion, rendering or external-reader/writer initialization symbols
(the linked PinBridge's independent runtime symbols are not a guarantee
about its allocation behavior). These are compilation/link results; stack
consumption, physical hardware execution and other cores remain untested.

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

The packaging and configurable profiles described above supersede this
initial baseline for ordinary Arduino IDE usage.

## AVR correctness and stack analysis

The configuration sketch now also tests oversized encoder writes and sizing
overflow, length narrowing, truncated tagged data, exact recursion limits
and wrapper state/error handling. The new runtime checks are exercised by the
native wrapper tests and compiled into the Nano configuration matrix.

Run the AVR compiler stack probe:

```sh
bash tests/arduino/measure-avr-stack.sh
```

Open stack_watermark/stack_watermark.ino in Arduino IDE to measure observed
stack high-water usage on a Nano (Serial Monitor 115200 baud). It has been
compiled with MINIMAL and FULL but not uploaded. See
[AVR_CORRECTNESS.md](../../design/AVR_CORRECTNESS.md) for the compiler-derived
bounds, exact scope, hardware procedure and updated PinBridge footprint.
