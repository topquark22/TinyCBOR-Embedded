# TinyCBOR for Arduino — Upgrade Requirements

Status: historical requirements document  
Resulting Arduino package: TinyCBOR-Embedded 1.0.0  
Target upstream release: TinyCBOR v7.1  
Original development branch: `upgrade-7.1`

## 1. Purpose and scope

Modernize the existing Arduino port of TinyCBOR, originally maintained by
TOKITA Hiroshi ([soburi/tinycbor](https://github.com/soburi/tinycbor)), while
retaining a usable general-purpose Arduino library. The upstream implementation
is maintained at [intel/tinycbor](https://github.com/intel/tinycbor).

This project is independent of PinBridge. PinBridge is an intended consumer of
the library, not the definition of its public API. In particular, PinBridge on
the classic Arduino Nano needs only a small, memory-conscious subset of CBOR.
It should use the same library with an appropriate build configuration rather
than maintain a separate fork of the encoder and parser.

This document defines requirements, not an implementation.

## 2. Upstream and compatibility

- Target the stable upstream [v7.1 release](https://github.com/intel/tinycbor/releases/tag/v7.1),
  not the developing upstream branch.
- Retain upstream C99 compatibility and the upstream public C API where
  supported on the target. Keep architecture-specific changes as small and
  isolated as practical.
- Retain the Arduino library packaging and existing C++ convenience interface
  (`tinycbor.h`, `TinyCBOREncoder`, `TinyCBORParser` and the `TinyCBOR`
  convenience object) wherever compatible with the available features.
- Maintain source compatibility for existing Arduino sketches using supported
  functions. Binary ABI compatibility between 0.5.3 and 7.1 is not required.
- Preserve existing examples and the Arduino `Print` integration where the
  corresponding optional features are enabled. Document necessary changes or
  unsupported functionality explicitly.
- Keep upstream and original Arduino-port copyright notices, licence and
  attribution. Preserve the existing repository history and make the
  relationship to upstream releases straightforward to track.

## 3. Platform support

Initial targets for compilation and validation:

| Board | Architecture | Particular concerns |
| --- | --- | --- |
| Classic Arduino Nano (ATmega328P) | AVR | 2 KiB SRAM, 16-bit int and size_t, normally 32-bit double |
| Seeed Studio XIAO SAMD21 | ARM Cortex-M0+ | Arduino SAMD core, memory footprint |
| Seeed Studio XIAO MG24 | ARM Cortex-M33 | Silicon Labs Arduino core and toolchain |
| NodeMCU ESP8266 (LoLin) | Xtensa LX106 | ESP8266 Arduino core and toolchain |

The port must remain extensible to additional Arduino architectures. Prefer
capability checks (integer widths, floating-point representation, available
C runtime facilities) over board-specific conditionals where possible.
An architecture must not be advertised as tested until it has passed the
appropriate tests.

## 4. Feature selection

The library should provide a full-feature configuration where the platform
can support it and a reduced configuration suitable for constrained devices.
Features should be selectable at build time; the exact configuration interface
will be designed during the upgrade.

| Capability | Full configuration | Nano / minimal configuration |
| --- | --- | --- |
| CBOR integer encoding/decoding | Required | Required |
| Booleans, null, byte strings, text strings | Required | Required |
| Definite-length arrays and maps | Required | Required |
| Indefinite-length items, tags, other simple values | Upstream-compatible where supported | Optional; may be excluded or rejected by the consuming protocol |
| Binary16 and binary32 floating-point values | Supported where practical | Optional |
| Binary64 floating-point values | Supported where the native representation or a correct conversion permits it | Not required |
| Additional validation and convenience APIs | Upstream-compatible where supported | Optional beyond safe parsing |
| Heap-allocating string duplication helpers | Optional | Not required |
| Diagnostic pretty-printing and Arduino Print integration | Supported where practical | Not required |
| JSON conversion and JSON streaming | Supported where practical | Not required |
| External reader/writer APIs | Upstream-compatible where supported | Optional; buffer-based encoding and decoding are sufficient |

The minimal profile is a library capability profile; the exact CBOR subset used
by PinBridge and SMP is defined by PinBridge's protocol and application
requirements. The table does not mandate that every optional API be physically
removed from a minimal build. The objective is to avoid unnecessary flash,
SRAM, stack and runtime dependencies.

Configurations must apply consistently to the C library translation units,
C++ wrappers and consuming sketch. They must not depend solely on a macro
defined in a sketch before including a header. Use upstream configuration
mechanisms where suitable, and document supported combinations and defaults.
Do not introduce runtime configuration overhead where build-time selection
is sufficient.

## 5. Correctness and resource constraints

### 5.1. CBOR encoding and decoding

- Follow [RFC 8949](https://www.rfc-editor.org/rfc/rfc8949) for the supported
  CBOR features, retaining interoperability with independent implementations.
- Preserve upstream integer and length semantics; check narrowing conversions
  before using a decoded length or integer in a smaller native type.
- Treat malformed, truncated, oversized and unsupported input safely. Do not
  silently reinterpret unsupported types or report successful encoding of
  incorrect data.
- When the minimal configuration omits a feature, define whether its API is
  unavailable or returns an explicit error; any remaining parser operations
  must handle or reject that wire representation safely.

### 5.2. Floating-point portability

CBOR binary16, binary32 and binary64 are wire representations, independent
of C/C++ type names. In the usual AVR toolchain, native double is 32 bits.
Upstream binary64 encoding/decoding and software half-float conversion
contain assumptions about native double representation that require review.

The minimal profile need not implement binary64 at all. It must not pass a
four-byte double to code that reads it as an eight-byte value, truncate a
binary64 bit pattern into a native float, or silently change its wire type.
Provide a correct conversion or an explicit unsupported result where
applicable. Native binary32 remains optional for the minimal profile.

Review AVR math and 64-bit integer formatting support separately from the
binary encoder and parser; diagnostic output must not dictate the minimum
runtime requirements for CBOR processing.

### 5.3. Memory and bounded processing

- Support caller-owned, fixed-size input/output buffers. The minimal
  encoding/decoding path must not require dynamic allocation.
- Bound parsing and recursive traversal of arbitrary input. Upstream's
  default recursion limit of 1024 is unsuitable for AVR. Select and document
  a conservative, configurable limit, validated against actual stack usage.
  A limit of eight is a starting point for investigation, not an established
  safe value.
- The minimal profile must not require hosted-only stream facilities such as
  open_memstream, JSON rendering or unrelated text formatting.
- Measure actual linked flash, static SRAM and worst-case stack consumption on
  AVR using representative sketches with the selected feature profile. Include
  application buffers when evaluating whether a configuration fits in 2 KiB.
  Do not claim a fixed resource budget until it has been measured.

## 6. Build and distribution

- Support installation and compilation as a source-based Arduino library
  using the Arduino IDE/CLI, without requiring users to run CMake separately.
- Supply the generated upstream version and export headers in an appropriate
  Arduino-compatible form.
- Keep optional or platform-specific sources from causing build failures
  merely because Arduino recursively compiles sources under src/.
- Preserve upstream build and test support where practical. Keep any
  Arduino-specific packaging changes distinct from upstream source changes.
- Identify the exact upstream tag and Arduino port revision in release
  metadata using an Arduino-compatible version scheme.
- Avoid claiming an exclusive Arduino Library Manager registration or
  replacing the existing published package without coordination.

## 7. Acceptance criteria

Before merging the upgrade into master:

- The four initial target boards build a representative encode/decode sketch
  with their documented core and toolchain versions. Test the full profile
  where supported and the minimal profile on AVR.
- The supported C and C++ interfaces pass appropriate unit and interoperability
  tests; existing examples compile or have their configuration limitations
  documented.
- Tests cover integer boundaries, buffer exhaustion, length overflow,
  truncated/malformed input, nesting limits, optional feature behaviour and
  supported floating-point types, including cases specific to 32-bit double.
- Minimal AVR builds are verified not to require the excluded hosted or
  heap-allocating facilities and have documented RAM/flash/stack measurements.
- The upstream release, local changes, limitations and configuration options
  are documented, and the changes are reviewable independently of PinBridge.

No source implementation or release is authorized by this design document.
