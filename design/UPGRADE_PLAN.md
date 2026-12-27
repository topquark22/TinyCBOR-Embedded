# TinyCBOR for Arduino — v7.1 Upgrade Plan

Status: historical upgrade plan (originally proposed, design only)  
Resulting Arduino package: TinyCBOR-Embedded 1.0.0  
Original development branch: `upgrade-7.1`

See [REQUIREMENTS.md](REQUIREMENTS.md) for scope and acceptance criteria.

## 1. Establish the baseline

The original Arduino fork was based on upstream TinyCBOR v0.5.3 and reported
version 0.5.3-arduino2. The initial development branch is based on its existing
master commit:

- Arduino baseline: `f79b9bb6706e5bfd56e404537c0c6e0dec0d9bf0`
  ([soburi/tinycbor](https://github.com/soburi/tinycbor/commit/f79b9bb6706e5bfd56e404537c0c6e0dec0d9bf0)).
- Upstream target: [intel/tinycbor v7.1](https://github.com/intel/tinycbor/releases/tag/v7.1)
  (`da6421f2b5b91e3468c0af7265117427ea73f19e`).

The initial history comparison identified 14 Arduino-port commits and 16
affected files beyond the old upstream base. The core encoder and parser were
largely unmodified by that port. The upgrade therefore starts by understanding
the port-specific changes rather than independently reimplementing upstream
CBOR functionality.

The prior source review also found that 70 of the 71 C API function names used
by the existing wrappers remain in v7.1. This is encouraging but is not proof
of source or behavioural compatibility.

## 2. Phase 1 — Prepare upstream integration

- Record the exact common ancestor, original Arduino changes and upstream tag.
- Examine the original Arduino patches individually and classify them as
  still needed, superseded upstream, obsolete or requiring redesign.
- Integrate v7.1 in a reviewable manner that preserves the original Arduino
  history and upstream attribution. Prefer an upstream merge with carefully
  resolved port-specific conflicts over rewriting the published branch history
  or replacing the repository wholesale. Determine the precise integration
  mechanics before touching source files.
- Keep master unchanged throughout development. Do not force-push over the
  original Arduino history.

Relevant original adaptations:

| Area | Review needed |
| --- | --- |
| `library.properties`, examples, keywords | Retain Arduino packaging and examples; update metadata when appropriate |
| `src/tinycbor.h`, `src/tinycbor.cpp` | Retain wrappers and Arduino Print support |
| `src/cborinternal_p.h` | Review AVR floating-point and math adaptations |
| `src/cborpretty.c` | Review AVR formatting and floating-point adaptations |
| `src/cborjson.h`, `src/cbortojson.c` | Reconcile Arduino streaming JSON interface with upstream |
| `src/open_memstream.c` | Revisit exclusion or replacement on targets without hosted stream facilities |
| Makefiles and old Qt test project | Reconcile with upstream CMake build and modern test setup |

Do not mechanically replay obsolete build patches.

## 3. Phase 2 — Build configuration and packaging

Upstream v7.1 uses CMake, generates version/export headers and conditionally
selects source files. Arduino's recursive library source compilation does not
honour CMake's source selection.

- Account for upstream `tinycbor-version.h` and `tinycbor-export.h`.
- Resolve the upstream release metadata discrepancy: the v7.1 tag currently
  declares 7.0 in CMakeLists.txt. Make any Arduino version correction explicit
  and preserve the exact upstream tag as the source of provenance.
- Evaluate upstream `CBOR_EXTERNAL_CFG`, `CBOR_NO_FLOATING_POINT`,
  `CBOR_NO_HALF_FLOAT_TYPE`, API guards, and
  `CBOR_PARSER_MAX_RECURSIONS`. CMake options such as
  `WITH_FREESTANDING`, `WITH_FLOATING_POINT`, and `WITH_CBOR2JSON`
  provide useful precedents but are not Arduino build options themselves.
- Decide how to provide consistent feature selection for every translation
  unit, compatible with Arduino IDE/CLI usage. In particular, verify the
  actual effect of each upstream macro; merely defining
  `CBOR_NO_FLOATING_POINT` does not remove all raw float APIs or resolve
  binary64 representation assumptions.
- Identify and conditionally exclude or guard hosted and optional source
  files as necessary. Do not rely on the linker to eliminate a compile-time
  dependency on an unavailable header or facility.
- Establish initial clean builds with core encoder/parser functionality
  before restoring optional features.

## 4. Phase 3 — Correctness on constrained targets

Review the following documented concerns before claiming Nano support:

1. Native type widths: AVR int, size_t, pointer and ptrdiff_t widths;
   range checks, lengths, and 64-bit integer operations.
2. Native floating-point representation: binary64 encode/decode and the
   software binary16 conversion path in upstream assume a particular double
   representation. Constrained profiles may reject or omit these features
   rather than pay for software binary64 conversion.
3. Bounded recursive traversal: choose a configurable recursion limit
   appropriate to the minimal profile, and evaluate the parser, validation
   and diagnostic traversal paths.
4. Avoid dynamic allocation in the minimal path: examine string duplication,
   formatting and buffer ownership separately from ordinary encoding and
   decoding.
5. Verify error handling for unsupported features, malformed input,
   overflow and insufficient output capacity.

The AVR profile must be usable without JSON, pretty-printing or binary64.
Do not let work on optional features delay validation of the minimal core.

## 5. Phase 4 — Compatibility and optional services

- Adapt the existing Arduino C++ wrappers to the upgraded public C API.
  Review changes to structures, error handling and nesting behaviour rather
  than assuming function-name compatibility is sufficient.
- Retain Arduino Print pretty-printing on targets where enabled; upstream
  still exposes `cbor_value_to_pretty_stream`.
- Rework or retain the Arduino port's `cbor_value_to_json_stream` API
  if JSON support is enabled. This API is not present in upstream v7.1.
  Upstream JSON conversion uses FILE-based output, and certain map-key
  conversions depend on open_memstream. Restore functionality where viable
  without introducing those dependencies into the minimal configuration.
- Review AVR fpclassify, 64-bit formatting and other legacy workarounds
  against the supported compiler and C runtime versions.
- Document feature differences that cannot reasonably be retained on a
  given architecture.

## 6. Phase 5 — Test and measure

Use the upstream tests for applicable functionality and supplement them with
Arduino-focused regression tests. The following is a proposed test matrix,
not a report of completed builds.

| Target | Required configurations |
| --- | --- |
| Host (native toolchain) | Upstream-compatible and minimal, where applicable |
| Classic Nano / ATmega328P | Minimal; other supported configurations as resources permit |
| XIAO SAMD21 | Full where supported and minimal |
| XIAO MG24 | Full where supported and minimal |
| NodeMCU ESP8266 | Full where supported and minimal |

Record board identifiers, Arduino core and compiler versions for repeatable
builds. Distinguish successful compilation from runtime tests on physical
hardware.

Tests should include RFC 8949 vectors and interoperability with an independent
CBOR implementation, boundary values and lengths, nested maps/arrays,
truncated input, buffer exhaustion, unsupported encodings and enabled
floating-point operations. Check binary64 paths explicitly on AVR, including
rejection in configurations without binary64 support. Verify regression fixes
for malformed or deeply nested data, including the issue addressed in
[Intel-SA-01326](https://www.intel.com/content/www/us/en/security-center/advisory/intel-sa-01326.html).

Measure representative minimal and full builds where supported. For the Nano,
report linked flash and static SRAM, evaluate stack usage including bounded
parsing of nested input, and include the RAM cost of caller-owned buffers.
Set practical configuration defaults based on the measurements.

## 7. Phase 6 — Documentation and release review

- Update installation instructions, supported platform information, feature
  configuration documentation and examples.
- Record upstream and Arduino-port versions, supported compatibility,
  limitations and regression coverage.
- Review the changes against the original fork and upstream v7.1; isolate the
  Arduino-specific patch set as much as practical for future upstream upgrades.
- Plan a distinct Arduino-compatible release version and consider contributing
  changes back to the original maintainer. Library Manager publication,
  tagging and merging into master are separate decisions.
- PinBridge may subsequently depend on a tested version of the library and
  choose its own minimal protocol feature set. No PinBridge changes are part
  of this upgrade plan.

## 8. References

- [Original Arduino port](https://github.com/soburi/tinycbor)
- [Upstream v7.1 source](https://github.com/intel/tinycbor/tree/v7.1)
- [Upstream v7.1 CMake configuration](https://github.com/intel/tinycbor/blob/v7.1/CMakeLists.txt)
- [Upstream v7.1 C API](https://github.com/intel/tinycbor/blob/v7.1/src/cbor.h)
- [Arduino library specification](https://docs.arduino.cc/arduino-cli/library-specification/)
- [RFC 8949 — CBOR](https://www.rfc-editor.org/rfc/rfc8949)
- [AVR-LibC FAQ — data types and ABI](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/FAQ.html)

The initial upgrade investigation was source-level only. No implementation,
compilation, hardware tests or resource measurements have been performed.
