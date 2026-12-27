# TinyCBOR for Arduino — Build-Time Configuration

Status: implemented; AVR correctness and static stack analysis completed, board validation and additional diagnostic backends outstanding\
Arduino package: TinyCBOR-Embedded 1.0.0  
Target: upstream TinyCBOR v7.1  
Original development branch: `upgrade-7.1`

See [REQUIREMENTS.md](REQUIREMENTS.md) and [UPGRADE_PLAN.md](UPGRADE_PLAN.md).

## 1. Objectives

A single Arduino library distribution should support both general-purpose
applications and memory-constrained applications such as PinBridge on the
classic Nano. An application should not need a modified copy of the CBOR
encoder or parser.

Configuration should:

- Select features at compile time, without introducing runtime configuration
  objects, dynamic allocation or runtime feature-selection overhead.
- Provide usable defaults and a small set of named profiles, plus explicit
  overrides for individual optional capabilities.
- Apply the same configuration to every library and application translation
  unit, including C sources, C++ wrappers and sketches.
- Preserve compatibility with upstream TinyCBOR and the existing Arduino
  interface where supported. Keep changes to upstream code minimal.
- Distinguish an application-requested feature from a capability actually
  supported by its target and toolchain.
- Never trade safe encoding, parsing, bounds checks or error handling for
  reduced memory usage.

The option names, defaults and mechanisms below define the public configuration
interface. See section 10 for the current implementation and platform limits.

## 2. Profiles

The selector is `TINYCBOR_PROFILE`:

| Symbolic value | Numeric value | Meaning |
| --- | ---: | --- |
| `TINYCBOR_PROFILE_AUTO` | 0 | Select the default profile for the target |
| `TINYCBOR_PROFILE_FULL` | 1 | Enable the available general-purpose library features |
| `TINYCBOR_PROFILE_MINIMAL` | 2 | Enable the essential buffer-based C API; opt into extras individually |

AUTO is the default. Initially, AUTO should select MINIMAL on the classic Nano
and comparable constrained AVR targets, and FULL on the validated SAMD21,
MG24 and ESP8266 targets. Unrecognized Arduino architectures should start with
conservative defaults rather than assuming unavailable facilities; they still
need platform testing.

This intentionally makes the default AVR build smaller than the original
Arduino port. Existing AVR sketches requiring the convenience wrappers or
diagnostic functions should select FULL or enable the specific features they
use. The compatibility impact must be documented prominently.

FULL means all features supported by the particular target, not an assurance
that every feature exists on every target. Its default choices may differ
on targets with different native floating-point representations or C runtime
facilities. An explicit application request to enable a feature the selected
target cannot support must produce a clear build-time error, rather than be
silently ignored.

MINIMAL means a lean, reusable library profile, not a separate CBOR dialect.
Its starting point is integer-only, using caller-owned buffers. PinBridge
should explicitly select MINIMAL on the Nano rather than relying on AUTO
remaining unchanged in future releases.

## 3. Feature options

Each feature switch is an integer preprocessor value, 0 (disabled) or 1
(enabled), with its default supplied by the selected profile. Invalid values
must be diagnosed. Explicit valid overrides take precedence over these
defaults, subject to dependencies and target capabilities.

| Option | FULL default | MINIMAL default | Purpose |
| --- | --- | --- | --- |
| `TINYCBOR_ENABLE_FLOAT16` | Where supported | 0 | Half-precision numeric encoding/decoding |
| `TINYCBOR_ENABLE_FLOAT32` | Where supported | 0 | Single-precision numeric encoding/decoding |
| `TINYCBOR_ENABLE_FLOAT64` | Where supported | 0 | Double-precision numeric encoding/decoding |
| `TINYCBOR_ENABLE_VALIDATION` | 1 | 0 | Extended upstream validation API |
| `TINYCBOR_ENABLE_HEAP` | Where supported | 0 | Permit allocation-dependent optional APIs, including string duplication |
| `TINYCBOR_ENABLE_EXTERNAL_IO` | 1 | 0 | External-reader and callback-writer APIs |
| `TINYCBOR_ENABLE_PRETTY` | Where supported | 0 | CBOR diagnostic rendering through callbacks |
| `TINYCBOR_ENABLE_STDIO` | Where supported | 0 | FILE-based optional rendering adapters |
| `TINYCBOR_ENABLE_JSON` | Where supported | 0 | CBOR-to-JSON conversion |
| `TINYCBOR_ENABLE_CPP_WRAPPERS` | 1 | 0 | Arduino C++ encoder/parser convenience interface |

"Where supported" means an explicitly validated implementation and target
capability, not simply successful detection of a header. FULL defaults are
resolved together so that they satisfy the documented dependencies.

### 3.1. Always-available core

All profiles retain the buffer-based C encoder and parser, including:

- Signed and unsigned integer processing with the upstream 64-bit API,
  rather than narrowing the wire format to the target's native int width.
- Booleans, null, byte/text strings, definite-length arrays and maps.
- Safe buffer access, length and overflow checks, error codes, basic
  validation, iteration, container handling and checked container closing.
- Sufficient recognition of CBOR syntax to handle or reject unsupported
  values safely.

Tags, indefinite-length items and additional simple values are retained as
upstream core functionality initially. They are not separate build switches.
Removing fundamental parser functionality would increase the maintenance
burden; its removal should only be considered later if measurements justify
it. PinBridge may impose stricter payload rules independently. Disabling a
feature in TinyCBOR is not a substitute for protocol-level validation.

Useful C convenience helpers that do not introduce unwanted dependencies may
remain available in MINIMAL. Whether unused code is eliminated by the linker
or omitted at compilation is an internal decision, provided the defined
feature and resource guarantees are met.

### 3.2. Floating-point options

The three options refer to CBOR binary16, binary32 and binary64, not C/C++
type names.

- FLOAT32 requires a verified IEEE binary32 representation and appropriate
  encode/decode routines. FLOAT16 requires FLOAT32 for the initial numeric
  conversion interface. This is a proposed design dependency, not a CBOR
  requirement.
- FLOAT64 initially requires a verified native IEEE binary64 representation
  and a correct implementation; a software conversion backend is a possible
  future extension but is not required for the Nano.
- With the usual classic Nano toolchain, native double is 32 bits. FLOAT64
  is consequently unavailable and an explicit request to enable it must
  fail. Do not use a cast to native double as evidence of binary64 support.
- The independent options control public numeric operations, including
  generic typed floating-point entry points. Disabled formats must not
  reach numeric conversions, even when data was received from the wire.
- Parser type inspection and structural skipping of floating-point items may
  remain available without enabling numeric operations. Basic structural
  validation must be safe; extended validation of disabled numeric types
  may return an explicit unsupported error when numeric interpretation is
  required.

Disabled typed operations should be omitted from the public interface where
practical. A generic function that remains necessary for enabled types must
return an appropriate error for disabled types (for example,
`CborErrorUnsupportedType`). In no case may a disabled binary64 operation
silently produce binary32 or reinterpret the first four bytes of the value.
Raw-byte APIs, if used, are not numeric encoders and must not be relied on to
enforce the application's CBOR subset.

### 3.3. Optional diagnostic and allocation features

- VALIDATION governs the extended upstream validation API. Basic parser
  correctness and bounds checks never depend on it.
- HEAP permits allocation-dependent optional library functionality. When 0,
  no enabled library path may require malloc, realloc, free or an equivalent
  allocator. Caller-supplied buffers and C++ wrappers using fixed storage
  are compatible with this setting.
- EXTERNAL_IO covers the upstream external-reader and callback-writer
  entry points; it does not disable ordinary buffer-based operations.
- PRETTY governs the callback-based diagnostic rendering API. STDIO governs
  adapters that use FILE and the corresponding runtime, not every occurrence
  of a standard I/O header. For the initial adapters, STDIO requires PRETTY.
  Diagnostic rendering must handle disabled numeric types explicitly.
- JSON initially requires PRETTY and HEAP, because the upstream JSON
  implementation uses diagnostic rendering and allocated temporary strings.
  The initial FILE-based backend also requires STDIO. A future verified
  callback-only backend could remove the STDIO dependency without changing
  the meaning of JSON. Do not require open_memstream on AVR; if a particular
  JSON mode is unavailable, reject it explicitly rather than report success.
- CPP_WRAPPERS governs the Arduino-specific classes and global convenience
  object. The wrappers must expose only enabled operations (or safely reject
  disabled types in generic operations). The Arduino Print methods depend on
  the relevant PRETTY or JSON feature, not on STDIO merely because they
  produce text.
- Error codes and error handling remain available; the optional use of
  human-readable error strings need not introduce a separate switch in
  the first version.

Validate dependencies after resolving explicit overrides. Do not silently turn
on a prerequisite the application explicitly disabled. For example, JSON=1
with HEAP=0 is an invalid initial configuration, as is FLOAT16=1 with
FLOAT32=0. If enabling a single feature would require other optional features,
the user must enable those prerequisites explicitly or use FULL.

## 4. Resource limits

| Option | Proposed default | Meaning |
| --- | --- | --- |
| `TINYCBOR_MAX_RECURSIONS` | 8 for constrained AVR; 32 for other initial Arduino targets | Maximum upstream recursive traversal budget |
| `TINYCBOR_MAXDEPTH` | 4 (existing Arduino wrapper default) | Fixed capacity of the wrapper's convenience encoder/value storage |

The recursion budget is a positive integer, initially constrained to
1–1024, and is mapped to upstream `CBOR_PARSER_MAX_RECURSIONS`. It limits
operations that use upstream recursive traversal, including applicable
validation and rendering operations. It is not a guarantee that all
manually managed container traversal is depth-limited, and its exact
relationship to nested containers and tags must be tested.

`TINYCBOR_MAXDEPTH` is only relevant if CPP_WRAPPERS is enabled. Preserve
its existing public name and storage-capacity interpretation; check bounds
whenever an additional wrapper container level is entered. The two limits
are independent and must not be treated as interchangeable. The wrapper's
capacity must be a positive integer within a range supported by the target.

The numeric defaults are provisional engineering starting points, not proven
safe stack sizes. In particular, the actual AVR limit must be validated
with representative application buffers and worst-case parser stack usage.
Do not automatically allocate buffers sized from the recursion limit.

No global packet size or input/output buffer size is imposed by TinyCBOR.
Callers own their buffers and supply the available lengths. PinBridge
determines transport message size, its application nesting limit and any
additional resource quotas.

## 5. Configuration sources and precedence

Arduino's library build compiles each C and C++ file independently. A define
in a sketch before including tinycbor.h affects that translation unit only;
it does not configure cborencoder.c, cborparser.c or tinycbor.cpp.

### 5.1. Shared configuration headers

Shared header layout:

| Header | Responsibility |
| --- | --- |
| `src/tinycbor_config.h` | C99/C++ compatible common entry point: profile identifiers, platform capabilities, profile defaults, override resolution and validation |
| `src/tinycbor_user_config.h` | Shipped empty override template for an installation-local configuration |
| `src/arduino/tinycbor_config.h` | Forwarding header for optional source guards; the resolved common header maps to upstream macros directly |

The common configuration must be reached automatically by the Arduino build
before every upstream public declaration, C++ wrapper declaration, or optional
source guard that depends on it. Prefer a small Arduino-specific inclusion hook
and upstream's external configuration facility rather than scattering
architecture tests throughout the encoder and parser. The header must be
self-contained in both C and C++; it must not include Arduino.h or depend on
sketch macros or include order.

All public configuration settings use the TINYCBOR_ prefix. Resolve them in
the following order:

1. Define stable symbolic profile identifiers and discover verified target
   capabilities from compiler/core information.
2. Read build-wide overrides supplied by the build system as preprocessor
   definitions.
3. Include an installation-local user configuration header (or an explicitly
   selected external configuration header, see below). It supplies additional
   overrides only for settings not already defined.
4. Use AUTO if no profile was selected and resolve it to FULL or MINIMAL.
   Expose the resolved choice through a read-only
   `TINYCBOR_EFFECTIVE_PROFILE` macro; keep the requested selector distinct.
   Fill remaining feature and resource settings from that profile and the
   validated target capabilities.
5. Check value ranges, feature dependencies, and capability constraints.
   Expose the resulting effective settings as integer macros. Translate them
   to the applicable upstream configuration macros.

The local override header must use conditional definitions so that build-wide
definitions win. Conflicting definitions are errors, not a supported way to
change a configuration. The platform capability results are read-only:
application settings may request fewer features but may not pretend that
an unsupported native representation or runtime facility exists.

Illustrative contents of a local configuration header for an application
that requires the minimal profile with binary32 support:

```c
#ifndef TINYCBOR_PROFILE
#define TINYCBOR_PROFILE TINYCBOR_PROFILE_MINIMAL
#endif

#ifndef TINYCBOR_ENABLE_FLOAT32
#define TINYCBOR_ENABLE_FLOAT32 1
#endif
```

An application requiring no floats selects MINIMAL alone.

### 5.2. Using the Arduino IDE and Arduino CLI

- The Arduino IDE's ordinary installation must work without manually
  passing compiler flags. Its default is AUTO. An installation-local
  user configuration header is an IDE-compatible way to change the
  profile when no global flag facility is available.
- Because modifying an installed library's local override affects other
  sketches using that installation, and updating the library may replace
  it, a project-specific override is preferable for repeatable builds.
- Arduino CLI and other configurable build systems should use identical
  compile-time definitions for all relevant C and C++ recipes, including
  sketch preprocessing. For example, a build-wide flag of
  `-DTINYCBOR_PROFILE=TINYCBOR_PROFILE_MINIMAL` selects the minimal profile.
  Arduino CLI supports overriding build properties such as
  `build.extra_flags`, `compiler.c.extra_flags` and
  `compiler.cpp.extra_flags`, but the property or combination that carries
  the setting depends on the selected board's platform recipes.
- Do not replace existing board/core-required flags to set a library
  configuration. Retain them and add the TinyCBOR definitions using a
  supported project/board build mechanism. The upgrade's build tests must
  establish the exact tested mechanism per core.
- Optionally support `TINYCBOR_CONFIG_HEADER` as a build-wide macro naming
  a project-owned configuration header (a correctly quoted include token).
  When specified, use that header instead of the installation-local header.
  Its directory must be accessible to all relevant translation units;
  relying on the sketch's directory being on the library's include path is
  not portable.
- A macro defined in only the sketch or in a consumer library's own header
  is not a supported override mechanism. Switching profiles requires
  rebuilding the library; cached or precompiled objects with different
  settings must not be reused.

There is one effective configuration per linked library instance, not one
per object, source file, or downstream library. Applications and dependent
libraries must agree on it.

### 5.3. Configuration consistency

Keep public C structure layouts independent of optional features wherever
practical. The C++ wrapper capacity can affect the layout of its
global convenience object and makes consistent configuration essential.

Design a compile/link-time configuration consistency check for settings
affecting public interfaces, object layout or feature behaviour (including
the wrapper capacity). Evaluate a configuration-specific link signature
as a way to reject mismatched objects without adding runtime checks or
significant SRAM usage. Test deliberate mismatches between a consuming
translation unit and separately compiled library objects. The exact
mechanism should be justified during implementation, not assumed to work
with every compiler, optimizer or linker.

## 6. Relationship to upstream configuration

Upstream v7.1 exposes configuration hooks but not the complete feature
selection required here. The Arduino options are a stable port-level
interface; adapt them internally to the upstream mechanisms.

| Upstream mechanism | Proposed use |
| --- | --- |
| `CBOR_EXTERNAL_CFG` and cbor_cfg.h | Bridge the resolved shared configuration into upstream |
| `CBOR_NO_FLOATING_POINT` | Suppress optional numerical floating-point functionality when all three formats are disabled |
| `CBOR_NO_HALF_FLOAT_TYPE` | Suppress conversion helpers when FLOAT16 is disabled |
| `CBOR_NO_VALIDATION_API`, `CBOR_NO_PRETTY_API` | Hide disabled declarations where upstream guards permit; also control associated implementations |
| `CBOR_PARSER_MAX_RECURSIONS` | Set the resolved recursive traversal budget |
| `WITH_FLOATING_POINT`, `WITH_FREESTANDING`, `WITH_CBOR2JSON` | CMake precedents for optional source selection, not Arduino CLI settings |
| `WITHOUT_OPEN_MEMSTREAM` and runtime facility checks | Avoid unsupported memory-stream functionality in optional JSON conversion |

Upstream API guards are not necessarily implementation guards. In particular,
`CBOR_NO_FLOATING_POINT` alone does not remove all raw floating-point
operations and does not fix the binary64/native-double issue. Each setting
must be checked against the exact v7.1 sources.

Arduino recursively compiles sources below src/, unlike upstream's selective
CMake source list. Optional and unsupported source files (including
open_memstream.c, cbortojson.c, cborpretty_stdio.c, cborparser_dup_string.c
and the half-float conversion sources) must be excluded or guarded before
their unsupported dependencies are encountered. Declarations and definitions
must agree. Simply placing a file in a subdirectory of src/ or hoping
link-time dead-code elimination will remove it is not sufficient.

Avoid requiring the Arduino configuration for ordinary upstream host builds;
retain native CMake configurations separately and test the Arduino profile
resolver on host builds through an explicit test mechanism. Conflicting
port-level and manually supplied upstream switches must be diagnosed.

## 7. Initial configuration examples

| Application | Profile | Overrides beyond the profile |
| --- | --- | --- |
| PinBridge on classic Nano | MINIMAL | None initially; enable extra types only if its protocol needs them |
| Nano sensor application with binary32 values | MINIMAL | FLOAT32=1 |
| Nano sketch using existing Arduino wrapper | MINIMAL | CPP_WRAPPERS=1; choose a suitable wrapper capacity |
| Nano application needing diagnostic output | MINIMAL or FULL | Enable PRETTY and, for Arduino Print, CPP_WRAPPERS, provided the features are supported |
| General-purpose SAMD21, MG24 or ESP8266 application | FULL or AUTO | As necessary for the application and target capabilities |

No separately maintained PinBridge-specific TinyCBOR profile is needed.

## 8. Configuration tests

The build-configuration implementation must be tested before release:

- AUTO, FULL and MINIMAL on the documented initial board/toolchain matrix,
  including explicit MINIMAL builds on 32-bit targets.
- Individual enabled-feature tests (including FLOAT32 on AVR), valid
  dependency combinations, and negative builds for invalid switches,
  out-of-range limits, unmet dependencies and unsupported FLOAT64 on AVR.
- Verify that a disabled operation is absent or reports the specified error,
  and that malformed or unsupported wire representations remain safe to
  inspect, skip or reject. Test combinations of the three float settings.
- Verify the common-header and build-wide override paths, precedence,
  sketch/library consistency, and rejection of intentionally mismatched
  configurations. Verify that a changed configuration invalidates stale
  library objects.
- Check the actual linker map and representative runtime behaviour of
  MINIMAL builds for excluded allocation, JSON, FILE and numeric conversion
  dependencies; do not infer resource savings solely from option macros.
- Measure AVR flash, static SRAM and worst-case stack consumption, including
  the wrapper when enabled, and adjust provisional defaults accordingly.
- Document validated platform/core versions, the available FULL features,
  the exact configuration steps and any limits in the released library.

## 9. References

- [Arduino library specification](https://docs.arduino.cc/arduino-cli/library-specification/)
- [Arduino platform specification: compilation recipes](https://docs.arduino.cc/arduino-cli/platform-specification/)
- [Arduino CLI compile options](https://docs.arduino.cc/arduino-cli/commands-reference/arduino-cli_compile/)
- [TinyCBOR v7.1 C API](https://github.com/intel/tinycbor/blob/v7.1/src/cbor.h)
- [TinyCBOR v7.1 internal configuration](https://github.com/intel/tinycbor/blob/v7.1/src/cborinternal_p.h)
- [TinyCBOR v7.1 CMake configuration](https://github.com/intel/tinycbor/blob/v7.1/CMakeLists.txt)

## 10. Initial implementation and limitations

The installed Arduino library now implements the profile resolver and all
ten option selectors with shared C99/C++ headers, dependency checks, feature
guards and configuration-specific API symbols. AUTO remains MINIMAL on all
currently unvalidated Arduino boards, including the planned SAMD21, MG24
and ESP8266 targets. It is not yet appropriate to default those targets to
FULL. The explicit Linux hosted-test backend defaults to FULL; it is a test
mechanism, not a board or Arduino production capability override.

| Feature | Classic Nano with AVR Boards 1.8.8 | Explicit Linux hosted test |
| --- | --- | --- |
| FLOAT16, FLOAT32 | Available; AVR compiled, portable binary16 conversion host-tested exhaustively | Available |
| FLOAT64 | Rejected: native double is 32 bits | Available |
| VALIDATION | Available | Available |
| HEAP | Available | Available |
| EXTERNAL_IO | Available | Available |
| CPP_WRAPPERS | Available | Available |
| PRETTY, STDIO | Rejected pending reliable AVR 64-bit and floating-point formatting adapters | Available |
| JSON | Rejected pending a verified FILE/memory-stream backend | Available |

The new binary16 conversion uses IEEE binary32 bits, implements
round-to-nearest/ties-to-even and canonicalizes NaNs. Floating-point
capabilities require compiler-reported IEEE representation widths and
matching floating-point/integer word order. Generic encoding rejects a
disabled width before reading the input pointer, and numeric getter
declarations for disabled widths are absent. Extended validation returns
unsupported when a disabled numeric width must be interpreted, including
shortest-encoding checks that need a disabled narrower format. Basic
validation can still skip received floating-point values structurally.

The initial wrapper repair includes resetting nesting state on initialization,
error propagation, bounds-checked enter/leave and checked encoder closing.
Public wrapper depth is 1–16 on AVR, 1–1024 elsewhere, when wrappers are
enabled. Callers may still set up their own fixed arrays using the C API.
The original Arduino convenience examples assume optional operations, so
they require an appropriate supported configuration; the examples have
not been rewritten.

The shared configuration validates build-wide overrides against the local or
project-owned header. All feature switches and resource limits should be
plain decimal integer literals (or macros expanding to those literals);
symbolic profile names are supported. Internal capability macros are
read-only. The old CBOR_EXTERNAL_CFG route remains for the standalone
historical staging regression test only; do not mix it with Arduino options.

For consistency, every externally linked C API and the C++ wrapper class
and global object names receive a signature containing the effective feature
bits, recursion limit and (when enabled) wrapper capacity. Source API names
are unchanged through header aliases. This rejects mismatched callers under
both native GCC LTO/section GC and AVR GCC LTO. Pure inline type inspection
that calls no linked symbol cannot check the signature, but shares the
unchanged C structure layout. The signature adds no runtime check or
static storage. The native CMake build does not use this Arduino namespace.

See [the Arduino tests](../tests/arduino/README.md) for commands and results.
The classic Nano profile matrix, host feature matrix, negative builds,
local/header precedence, cache rebuilds, and deliberate link mismatches have
been tested. The subsequent AVR review and conservative compiler-derived stack bounds
are documented in [AVR_CORRECTNESS.md](AVR_CORRECTNESS.md). Physical
execution/stack watermark measurements, the other Arduino cores and a
complete upstream CMake/test-suite run remain required before release.
