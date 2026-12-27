# TinyCBOR for Arduino — Original Port Audit

Status: historical source-level audit (before implementation or upstream merge)  
Resulting Arduino package: TinyCBOR-Embedded 1.0.0  
Original development branch: `upgrade-7.1`  
Target upstream release: v7.1

See [REQUIREMENTS.md](REQUIREMENTS.md), [UPGRADE_PLAN.md](UPGRADE_PLAN.md)
and [CONFIGURATION.md](CONFIGURATION.md).

## 1. Scope and evidence

The Arduino port by TOKITA Hiroshi is based on upstream v0.5.3.
This audit identifies the actual port-specific commits, their purpose and
their proposed disposition when integrating upstream v7.1. It also records
specific implementation hazards identified while examining the original code.

The following immutable revisions were used:

| Revision | Commit |
| --- | --- |
| Upstream v0.5.3 and common ancestor | [755f9ef](https://github.com/intel/tinycbor/commit/755f9ef932f9830a63a712fd2ac971d838b131f1) |
| Original Arduino port, 0.5.3-arduino2 | [f79b9bb](https://github.com/soburi/tinycbor/commit/f79b9bb6706e5bfd56e404537c0c6e0dec0d9bf0) |
| Upstream v7.1 | [da6421f](https://github.com/intel/tinycbor/commit/da6421f2b5b91e3468c0af7265117427ea73f19e) |

GitHub's [original port comparison](https://github.com/intel/tinycbor/compare/v0.5.3...soburi:master)
identifies 14 commits after the common ancestor (13 non-merge commits and one
merge commit), affecting 16 distinct files in the net change. The
[comparison with v7.1](https://github.com/intel/tinycbor/compare/soburi:master...v7.1)
identifies 177 upstream commits and the same 14 port commits on the divergent
histories.

The audit used the per-commit changes and complete source blobs referenced by
the original port tip and the exact upstream tag. It is not based merely on
commit subject lines. The classifications below are proposed integration
decisions based on static inspection; compilation, runtime tests and actual
merge-conflict resolution remain future work.

## 2. Commit-by-commit inventory

The order below is the order of the original port history.

| Original commit | Purpose and disposition |
| --- | --- |
| [aea531a9](https://github.com/soburi/tinycbor/commit/aea531a9e4c1a9ef67b796eece3211513502777c) — CBOR-to-JSON: Add API for output JSON to stream | **Adapt.** Introduces the port-specific `cbor_value_to_json_stream` callback API and a FILE adapter. Retain the public streaming interface when JSON is enabled, but implement it against the v7.1 JSON logic. |
| [c2301dbb](https://github.com/soburi/tinycbor/commit/c2301dbbc8e37c5491cfdb85e60766e858d0d7bb) — CBOR-to-JSON: Output map-key directly to a stream | **Redesign.** Removes the need for a memory stream when stringifying keys by rendering them directly and retaining iterator copies for repeated keys. Preserve the portability objective, not the old implementation. |
| [ee7c5560](https://github.com/soburi/tinycbor/commit/ee7c556093be4189c412dc1f37e823cf37203817) — Tests: Use JSON stream API for parsing value | **Adapt tests.** Uses a QString-backed callback instead of open_memstream. Retain the idea of testing the callback API against the current test vectors; use the modern Qt6/CMake test layout. |
| [070143a9](https://github.com/soburi/tinycbor/commit/070143a95052a2f618d1dbd559afb340ddb4d3be) — Enable "CBOR to JSON" APIs also in MSVC | **Obsolete build patch.** Changes Makefile.nmake and tests/tests.pro. Keep cross-platform JSON support as a goal, but use the v7.1 CMake options and capability checks; do not restore the obsolete build files. |
| [7be0aa00](https://github.com/soburi/tinycbor/commit/7be0aa0044b61b851900a1b1cf5f517c94f82eeb) — Remove open_memstream.c | **Do not replay the deletion.** Retain upstream's optional memory-stream compatibility implementation for hosted builds. Guard/exclude it for Arduino configurations without the necessary facilities. |
| [d9e23c78](https://github.com/soburi/tinycbor/commit/d9e23c7808fbeca7cc681e0aa9194a2ef12086e5) — Add a make variable to pass options to compiler on configuring | **Obsolete build patch.** CONFIGURE_FLAGS passed toolchain options through the old Makefile configure probes and subsequent compilation. Use CMake toolchain settings and consistent Arduino build-wide configuration instead. |
| [25909679](https://github.com/soburi/tinycbor/commit/25909679f02aa00cc9d11e7de825266e17e52d16) — Add unistd function check | **Obsolete build patch.** Probes dup() and suppresses the hosted command-line tools when absent. Retain the separation of embedded library and hosted tools using CMake/source packaging, not a dup() probe. |
| [084e7da3](https://github.com/soburi/tinycbor/commit/084e7da35fa53c3a637eb6058f930ab37eed1e51) — Define fpclassify macro | **Conditional adaptation.** Supplies an AVR math classification fallback when libc lacks the macro. Upstream still calls fpclassify in optional diagnostic paths; verify against each target toolchain before retaining a guarded fallback. |
| [b1985b73](https://github.com/soburi/tinycbor/commit/b1985b73ed89a964f354028e2673f26b0dd8c167) — Clamp uint64 value to cast correctly in the AVR environment | **Superseded; discard.** Upstream no longer converts ordinary CBOR integers to double for JSON output. Clamping also modifies the original integer before conversion and precision-loss metadata can be produced. |
| [7eafb21c](https://github.com/soburi/tinycbor/commit/7eafb21cbdd16bd67f1a40542338f2835ea6ce91) — Add uint64_print_dec() and uint64_print_hex() | **Adapt selectively.** The decimal/hexadecimal callback helpers remain relevant on AVR, but the old lossy JSON number path is obsolete. Preserve the separate Base64 integer-promotion fix identified in this same commit. |
| [41dca93a](https://github.com/soburi/tinycbor/commit/41dca93aac788e60bf33a3646841b5764183f8f0) — Add Arduino api | **Retain and adapt.** Introduces the Arduino library metadata, keywords, examples, public C++ wrapper and Print integration. These are the essential Arduino-specific assets; make them configuration-aware and correct inherited wrapper defects. |
| [0ea796d7](https://github.com/soburi/tinycbor/commit/0ea796d7c950298437aba82b3739c7e95c904450) — Supporting use with new ArduinoAPI | **Retain intent and adapt.** Supports both globally scoped Print and arduino::Print through ARDUINO_API_VERSION. Verify actual core headers and remove the requirement for fragile include ordering. |
| [09e628b3](https://github.com/soburi/tinycbor/commit/09e628b3d4924b4a00cd34b26db2198a3ad95b47) — Merge pull request #2 | **Historical only.** Merges 0ea796d7; the first-parent diff repeats that change, not another independent port adaptation. Preserve the merge history but do not replay it separately. |
| [f79b9bb6](https://github.com/soburi/tinycbor/commit/f79b9bb6706e5bfd56e404537c0c6e0dec0d9bf0) — Bump to 0.5.3-arduino2 | **Superseded metadata.** Preserve the old release identity in Git history. Select the new Arduino-compatible release version separately. |

## 3. JSON conversion and streaming

### 3.1. Reconcile with current upstream rather than restoring the old JSON file

The original port's first two changes generalize FILE-oriented output into a
CborStreamFunction callback, then avoid open_memstream by streaming a
stringified key directly. The Arduino C++ wrapper's to_json method depends
on the resulting cbor_value_to_json_stream API.

At v7.1, upstream still declares only cbor_value_to_json_advance and
cbor_value_to_json in [src/cborjson.h](https://github.com/intel/tinycbor/blob/v7.1/src/cborjson.h).
The callback-based pretty printer is still present in cbor.h, but there is
no upstream JSON callback counterpart. The old Arduino adaptation therefore
still provides useful functionality.

However, the intervening upstream changes are substantial. Examples:

| Upstream commit | Relevant improvement to preserve |
| --- | --- |
| [e6924451](https://github.com/intel/tinycbor/commit/e6924451a9d4cc45693a17b2b0cca64bedbc8434) | Bounded traversal of nested JSON conversion |
| [e072bc1d](https://github.com/intel/tinycbor/commit/e072bc1d7872e21c075305cecb5d0f9b772aba13) | Proper JSON string escaping, including keys |
| [7c349dbb](https://github.com/intel/tinycbor/commit/7c349dbb6b8d76db39383b226d3ebdf59b8ab37d) | Allocation-failure checking |
| [6d31efad](https://github.com/intel/tinycbor/commit/6d31efad9ac5a1b4a6acd0ea7728eeab8e9af811) | Overflow checks for JSON allocation sizes |
| [d0a6def0](https://github.com/intel/tinycbor/commit/d0a6def07b910362947d89192acb9142aff50c02) | Avoid out-of-range floating-point-to-integer conversions |
| [64da0f47](https://github.com/intel/tinycbor/commit/64da0f471a882fdb9b680cc19baa50146fc41d28) | Exact decimal output of CBOR integers |
| [213155c8](https://github.com/intel/tinycbor/commit/213155c8729b07dea836c5ac6e807a089486bf7b) | UTF-8 validation when converting to JSON |

The old port's map-key and text-value paths use quoted %s output without the
current escaping logic. They cannot correctly represent arbitrary strings
containing quotes, backslashes, control characters or embedded NULs.
Its JSON converter also lacks the current explicit recursion budget. Reusing
that entire file would lose upstream corrections, including fixes for malformed
input and resource handling.

Keep upstream v7.1 as the authoritative implementation. When adapting it to
a callback, preserve escaping, UTF-8 validation, length and allocation checks,
recursion accounting and error propagation throughout the conversion. A
callback-based renderer must not claim that a partial write or failed
conversion produced complete JSON.

### 3.2. Memory-stream dependency and repeated map keys

Upstream's stringify_map_key uses open_memstream to render arbitrary
non-text CBOR map keys before escaping them into JSON strings.
CMake now probes for open_memstream and possible compatibility mechanisms
(funopen, including the picolibc variant, or fopencookie). With
WITHOUT_OPEN_MEMSTREAM, the non-string-key conversion path can return
CborErrorJsonNotImplemented.

The Arduino port's strategy of copying a CborValue and then rendering the
key again assumes rereadable input. Upstream v7.1 also has an external-reader
API; copied iterators may refer to the same advancing reader token. Copying
the iterator is not a general rewind mechanism for external input.
The replacement streaming design must avoid requiring arbitrary reader
rewind, or explicitly limit the supported input and conversion modes.
When emitting metadata, the escaped key must be used consistently.

The streaming backend also still needs temporary storage or allocation
for some conversion operations; absence of open_memstream does not imply a
heap-free JSON implementation.

Proposed staged treatment:

- Retain upstream FILE-based JSON conversion and its tests on supported
  hosted platforms.
- Provide the port callback API only when the JSON feature is enabled and
  the corresponding implementation and tests are ready.
- On platforms without memory-stream facilities, provide correct supported
  modes or return a documented error for unavailable modes. Do not restore
  the old direct-key algorithm without testing escaping, metadata and
  reader semantics.
- Preserve the original host compatibility source, but exclude or guard it
  on Arduino builds that cannot compile it. JSON remains outside the
  MINIMAL profile and need not delay core support.

## 4. AVR integer and floating-point adaptations

### 4.1. Integer clamping is obsolete

In the old JSON integer conversion path, b1985b73 clamps the raw unsigned
magnitude before converting it to native double to avoid an AVR conversion
problem at the upper end of the uint64_t range. This can lose the original
magnitude before it is recorded in the conversion metadata.

Upstream [64da0f47](https://github.com/intel/tinycbor/commit/64da0f471a882fdb9b680cc19baa50146fc41d28)
removed this conversion strategy. At v7.1, ordinary integers, booleans and
null delegate to the pretty printer for exact text output. The pretty printer
also deliberately handles the CBOR negative integer -2^64, whose absolute
magnitude cannot fit in uint64_t.

Discard the clamp and its old float-mediated integer printing path entirely.
Full-precision integer output must not depend on native double or float.
The AVR formatting adapter must preserve the upstream behaviour at all
integer boundaries. The separate upstream safeguards for conversion of
actual floating-point values still need to be retained.

### 4.2. Formatting and Base64 promotion fix

The 7eafb21c change implements uint64_dec_stream and uint64_hex_stream
and chooses them for AVR rather than relying on 64-bit printf formats.
Upstream v7.1 still uses PRIu64/PRIx64 in pretty/JSON conversion.
The need for an alternate formatter depends on the target's integer format
macros *and* its actual printf implementation; availability of the macros
alone is insufficient.

Keep the idea of a small integer formatter in the optional diagnostic
implementation. Do not place it unconditionally in the internal header:
the helper refers to CborStreamFunction, which may be absent when the
pretty API is disabled.

Two details require specific attention:

- The old helpers ignore the return value of the callback when writing
  the lone digit zero. Propagate output failures for every digit, including
  zero. Preserve exact unsigned, negative (including -2^64), tag and
  hexadecimal metadata output.
- The same commit changes the Base64 packing expression in
  generic_dump_base64 to widen the first byte to uint_least32_t before a
  16-bit shift. This is independent of the formatting changes and is not
  present in upstream v7.1. Both the 16-bit shift and the adjacent 8-bit
  shift must use a sufficiently wide unsigned type on platforms with
  16-bit int. The first group takes this scalar path even under GCC.
  Retain the intent and review all byte-packing expressions for integer
  promotion hazards; do not simply copy the original one-operand cast.

Base64 output is optional diagnostic functionality and does not justify
including JSON or a formatter in minimal core builds.

### 4.3. Math classification and native type representations

The original fpclassify fallback is guarded by __WITH_AVRLIBC__ and the
absence of an fpclassify macro. Validate availability of the actual math
classification facilities in each supported toolchain before deciding
whether a fallback is necessary. Keep such code local to numerical
functionality that requires it.

A distinct problem is *not* addressed by any of the 14 port commits:

- Usual AVR native double is binary32. Both original and v7.1
  cbor_encode_double pass the native double address to the generic
  floating-point emitter, which reads a uint64_t for CborDoubleType.
- cbor_value_get_double decodes eight bytes into uint64_t and copies
  sizeof(double) bytes into the destination. With a four-byte double,
  this does not perform a binary64-to-binary32 conversion.
- The software encode_half in cborinternal_p.h assumes an eight-byte
  binary64 double and copies eight bytes from it. The newer separate
  half-float conversion sources do not remove this assumption when
  that software path is selected.

Do not rely on CBOR_NO_FLOATING_POINT alone to suppress all of these APIs.
Implement the feature selection and correct unsupported behaviour described
in [CONFIGURATION.md](CONFIGURATION.md). Initially, FLOAT64 must not be
enabled on the classic Nano. Enable FLOAT16 only after the selected numeric
conversion backend has been validated on the architecture; FLOAT32 is
independently optional.

These are source-level findings; no particular compiler or hardware failure
has yet been reproduced.

## 5. Arduino public interface and packaging

### 5.1. Interface compatibility

Keep library.properties, keywords.txt, both Arduino sketches and the
tinycbor.h/tinycbor.cpp convenience interface as identifiable port assets.
Reconcile them against the effective configuration rather than replacing
them with a new library API.

A function-name comparison of the complete wrapper sources with the v7.1
public headers identifies 71 distinct cbor_* function calls. Seventy names
are present upstream; the sole missing name is cbor_value_to_json_stream.
This is a name-based check, not proof of signatures or behaviour.

The C encoder and parser themselves were not changed by the Arduino port.
Use the new upstream versions, including the structures with external-reader
and callback-writer support. In particular, CborEncoder, CborParser and
CborValue have evolved; all users and wrapper storage must be compiled
against the same headers. Do not attempt to retain old binary struct layouts.

The ArduinoAPI compatibility commit distinguishes global Print from
arduino::Print using ARDUINO_API_VERSION; the header explicitly assumes
Arduino.h was already included by a .cpp consumer. Keep support for both
Print types but verify that the relevant Arduino API declarations are seen
consistently and that a normal include order works on each initial board.
When the wrapper or diagnostic features are disabled, the minimal C API
must not depend on Arduino Print or JSON declarations.

### 5.2. Existing wrapper defects and regression tests

The following issues were identified independently of any v7.1 changes.
They should be resolved as part of adapting the wrappers, not by adding
unnecessary dependencies to the core encoder/parser.

| Finding in original sources | Proposed treatment |
| --- | --- |
| print_printf in tinycbor.cpp uses a 256-byte stack buffer, then passes the vsnprintf return value directly to Print::write. The return value can be negative or describe output longer than the stored text. The write result is also ignored. | Validate the formatting result before writing, never read more bytes than are present, and propagate partial-write/failure conditions; consider bounded incremental formatting rather than large AVR stack buffers. Test boundary and overlong strings. |
| The ordinary wrapper constructors and set_encoders/set_values do not initialize all nesting and parser state. Global TinyCBOR storage is zero-initialized, which masks some of these problems for the examples. | Define initialization, reinitialization and invalid-state behaviour for independently created wrappers and the convenience object. Test stack-allocated objects and reuse after failure. |
| Container operations change wrapper nesting state around upstream calls, sometimes even on failure. Parser enter_container increments depth before checking the upstream result; leave_container decrements before the operation and updates key state before advancing the parent. | Review state transitions and recovery carefully, preserve upstream buffer-exhaustion sizing semantics (not all encoder errors imply an uninitialized child), and prevent invalid iterator use or depth-array access after failed operations. |
| Parser init returns the upstream error through _clr_err, which clears the stored error even when initialization failed; several query methods also clear it. | Specify how the return value and get_error relate and test malformed input and follow-up calls. Preserve intended source compatibility without reporting false success. |
| Parser get_tag returns int, although CborTag is uint64_t. | Provide a compatible path to obtain full-width tag values or explicit range errors. Do not silently truncate large tags, particularly on 16-bit AVR. |
| Wrapper fields, inline methods and the convenience object are unconditionally exposed when ARDUINO is defined, including float, validation, pretty and JSON methods. | Gate optional features and global storage according to CONFIGURATION.md. Retain the public TINYCBOR_MAXDEPTH configuration, and verify mismatched capacities cannot silently create incompatible object layouts. |

These findings indicate areas requiring review and regression coverage.
They are not a mandate to redesign the public API or silently change every
legacy convention. Preserve established behaviour where safe and document
necessary compatibility differences.

### 5.3. Metadata, examples and keywords

The original library.properties uses version 0.5.3-arduino2,
architectures=* and includes=tinycbor.h. Retain attribution to the
original Arduino author and upstream contributors. Do not publish a new
version or imply all architectures were validated merely because the
metadata permits compilation.

The original parse example invokes pretty_print and to_json and reads
floating-point values; the encode example uses float operations. These
examples cannot serve as the only minimal-build acceptance tests. Preserve
them as examples of optional functionality where enabled, and add a
minimal buffer-based C API sketch during implementation. Guard or document
optional requirements explicitly. Keep keywords consistent with the actual
public interface.

## 6. Build and test files

The four host-build-related patches no longer fit the v7.1 build system:
Makefile, Makefile.configure, Makefile.nmake and tests/tests.pro have been
removed upstream. Keep the upstream build architecture, including its C99
library, CMake toolchain configuration, feature options and Qt6 tests.
Do not bring those legacy files back during conflict resolution.

Upstream CMake conditionally selects library source files and generates
tinycbor-version.h and tinycbor-export.h. The v7.1 tag's CMakeLists.txt
declares version 7.0; record the actual release provenance and make the
Arduino metadata correction explicit. Decide the distribution version later.

Arduino compiles nested library sources recursively, so CMake's conditional
source selection does not translate automatically to Arduino. Implement the
shared configuration and source guards specified in CONFIGURATION.md;
particularly avoid compiling open_memstream.c unconditionally.

The upstream tojson test still calls open_memstream. The original port's
QString stream adapter is a useful approach to modernizing callback-specific
tests and avoiding that dependency, but do not replace the current test
vectors and expected results with the old suite. In particular, v7.1 tests
now expect exact integers beyond the precision of JavaScript doubles,
including -2^64.

## 7. Net file inventory and integration decisions

The following table covers all 16 net changed files in the original
port comparison, grouped by their disposition.

| Paths | Proposed resolution |
| --- | --- |
| Makefile, Makefile.configure, Makefile.nmake, tests/tests.pro (4) | Accept upstream removals; retain the embedded/host separation goals under CMake and Arduino packaging. |
| src/cborinternal_p.h (1) | Upstream base plus narrowly scoped and tested AVR/configuration adaptations. Do not copy the old header. |
| src/cborpretty.c (1) | Upstream base plus optional integer formatting and supported numeric-type adaptations. |
| src/cborjson.h, src/cbortojson.c (2) | Upstream base; preserve the port-specific callback API when its modern implementation is available. Avoid stale declarations or unresolved symbols while JSON is disabled. |
| src/open_memstream.c (1) | Restore upstream hosted compatibility source; exclude/guard it on unsupported builds. |
| tests/tojson/tst_tojson.cpp (1) | Retain upstream tests; add or adapt streaming-specific tests. |
| src/tinycbor.h, src/tinycbor.cpp (2) | Retain and adapt the existing Arduino wrappers. |
| examples/cbor_encode_sample/cbor_encode_sample.ino, examples/cbor_parse_sample/cbor_parse_sample.ino (2) | Retain and document/guard their optional features. |
| keywords.txt, library.properties (2) | Retain Arduino packaging and interface metadata; update when the port is ready. |

Nine of these paths also changed in upstream between v0.5.3 and v7.1:
the three Makefiles, tests/tests.pro, src/cborinternal_p.h, src/cborpretty.c,
src/cbortojson.c, src/open_memstream.c and tests/tojson/tst_tojson.cpp.
This is an overlap inventory, not a claim that all nine will produce Git
merge conflicts. The actual merge has not been attempted.

The remaining paths include Arduino-specific additions and the cborjson.h
extension. A conflict-free automatic merge does not guarantee that an old
declaration or unconditional wrapper method is compatible with v7.1.

## 8. Proposed integration sequence after approval

1. Integrate the exact upstream v7.1 commit into upgrade-7.1 with an explicit
   merge preserving the original Arduino history and upstream ancestry.
   Resolve obsolete host build files in favour of current upstream.
   Retain the Arduino-specific additions and design documents. Use the
   file inventory above as a checklist; inspect the actual merge diff.
2. Establish a C-only core baseline and the shared configuration system.
   Supply the generated headers, guard the optional source files, fix
   constrained-target compilation issues and ensure correct behaviour for
   disabled numeric formats. Build and test minimal profiles before
   restoring diagnostics.
3. Adapt the retained C++ wrappers and their feature guards, addressing
   the identified initialization, bounds, error and Print adapter issues.
   Build original and minimal example sketches under their documented
   configurations.
4. Integrate the optional AVR formatter and modern JSON callback API
   against v7.1, preserving the newer correctness and resource protections.
   Test full-width integers, zero and failing callbacks, Base64 promotion
   cases, UTF-8 and JSON escaping, oversized inputs, nesting limits and
   unsupported conversion modes. Do not make these features prerequisites
   for PinBridge on the Nano.
5. Validate the board/core matrix and feature combinations, measure linked
   size and stack/SRAM cost, and prepare documentation/release material
   according to the existing upgrade plan.

Use reviewable commits for distinct functional changes. Retain the upstream
and original port history; no force-push or separate, permanently divergent
PinBridge copy is proposed. Keep master unchanged until the upgrade is
tested and reviewed.

The audit does not establish that any architecture already builds with v7.1.
It introduces no code, new build files, upstream merge, tests or releases.
