# AVR correctness and stack usage

Arduino package: TinyCBOR-Embedded 1.0.0

Target: classic Arduino Nano (ATmega328P, 2 KiB SRAM); upstream TinyCBOR v7.1
with the Arduino configuration implementation. This is a source review,
regression test and compiler stack analysis, not hardware certification.

## Correctness changes

- The encoder compares output lengths as unsigned sizes instead of subtracting
  potentially negative 16-bit signed values. A failed large append does not
  copy through an overrun or wrap the required-size counter. OOM accounting
  continues for subsequent operations; an unrepresentable count saturates at
  SIZE_MAX and returns CborErrorDataTooLarge. The C API's bytes_needed field
  is now size_t (same size on the tested toolchains). Buffer size is meaningful
  only after successful encoding.
- Unchecked C signed-integer getters perform the wire complement in uint64_t
  before narrowing, avoiding signed negation overflow. Their existing
  unchecked narrowing semantics remain; use checked getters for range errors.
- String transfer and offset arithmetic reject unrepresentable combined
  lengths, including in the external-reader path. String duplication rejects
  length SIZE_MAX instead of wrapping when reserving the terminating byte.
- Basic validation checks the payload of an outermost tag rather than stopping
  at the tagged item's header. Tags are skipped iteratively by basic validation;
  extended validation counts both tags and containers against its recursion
  budget. Both traversals can enter exactly N nested containers, then inspect
  a leaf at budget zero. A further container is rejected before recursion.
  Extended validation without numeric checks can inspect disabled floating
  formats structurally; requesting shortest or finite floating-point
  validation still requires the relevant numeric support.

### C++ wrapper behaviour

Default-constructed wrappers must be bound to a nonempty caller-supplied
state array and initialized with a valid buffer. Failed parser initialization
does not expose the uninitialized iterator; queries do not clear get_error().
The error records the most recent fallible operation, not a permanently
latched error. Callers must check it even when a getter returns zero/false.

Buffer-backed advances, string copies, tag skipping and container exits
commit the iterator only on success. A failed copy can modify the caller's
output bytes, but does not consume the value. A failed advance preserves the
previous iterator, permitting inspection or reinitialization; invalid
type/EOF operations fail without calling upstream APIs with violated
preconditions. Encoder OOM-only sizing and nesting behaviour are preserved;
after other encoder errors, reinitialize before encoding a new message.
Do not copy wrappers by value or share their state arrays between concurrent
operations; they refer to caller-owned state. Direct get_value() access is
an escape hatch and callers must obey the underlying C API's preconditions.

Intentional wrapper compatibility changes:

- get_tag() now returns CborTag (64 bits). A caller that explicitly assigns
  to int or prints through a narrowed cast will still lose information.
- get_int() and get_int64() now perform checked conversions, as do the
  explicitly named checked variants. A range error leaves the value in place
  and returns zero; the C API still offers unchecked getters.
- get_half_float() consumes the value on success, like other numeric getters.
- get_buffer_size() returns zero when not initialized or after OOM. Use
  get_extra_bytes_needed() when the only error was OOM.
- Diagnostic Print methods preserve the iterator on output failure. They may
  have emitted partial output. AVR diagnostic/JSON support remains disabled.

## Stack analysis

Run with the Nano's AVR GCC toolchain (tested with GCC 7.3.0, the
Arduino AVR Boards 1.8.8 package):

```sh
bash tests/arduino/measure-avr-stack.sh
```

If the compiler executables are not on PATH, set AVR_GCC, AVR_GXX and
AVR_OBJDUMP to their paths. The runner supports Cygwin path conversion.
Python 3.8 or newer is required. TINYCBOR_STACK_DEPTHS overrides the default
budgets of 1, 4 and 8.

The ATmega328P probe uses -Os, -flto, section GC and GCC's link-time
-fstack-usage output (the same optimization level and LTO mode as the
Arduino AVR core). Separate noinline roots retain representative C and
C++ entry points while the library underneath is optimized together.
The script analyzes the linked disassembly, includes nested call frames
and return addresses, charges tail jumps conservatively as calls, and
bounds recursive parser/validator calls by the configured budget plus
one leaf frame. Linked assembly leaf helpers are checked for stack
allocation; internal string iteration callbacks are included. External
reader/writer callbacks are outside the buffer-based analysis. Unexpected
recursion, unclassified indirect calls or stack allocations fail analysis.

These numbers are conservative static upper bounds for the **linked probe
entry points**, not measured high-water marks on a physical board or a
certificate for every possible application build. LTO can change frames
when linked with a different application. Caller frames, caller buffers,
interrupt handlers, external callbacks, allocator use, the Arduino
runtime and heap are not included in these numbers. They cannot be
subtracted from a board's SRAM and called the remaining safe stack.

### Results (bytes)

| Profile / operation | Budget 1 | Budget 4 | Budget 8 |
| --- | ---: | ---: | ---: |
| MINIMAL advance | 117 | 186 | 278 |
| MINIMAL basic validation | 131 | 200 | 292 |
| MINIMAL map lookup | 134 | 203 | 295 |
| FULL advance | 145 | 214 | 306 |
| FULL basic validation | 159 | 228 | 320 |
| FULL map lookup | 162 | 231 | 323 |
| FULL extended validation | 263 | 515 | 851 |
| FULL wrapper advance | 166 | 235 | 327 |
| FULL wrapper extended validation | 269 | 521 | 857 |

The nonrecursive encode probe was bounded at 59 bytes; container creation
and close at 56 bytes. MINIMAL string copy was 76 bytes, FULL 104 bytes.
The recursive advance frame in this LTO build is 23 bytes and the FULL
validation frame is 84 bytes, accounting for the different slopes.
The default budget remains eight (AVR); for applications enabling extended
validation, four is a more conservative starting point when memory is
limited. The wrapper storage limit is independent of the recursion budget.

## Hardware measurement

Open tests/arduino/stack_watermark/stack_watermark.ino in Arduino IDE,
select the Nano, compile and upload; open the Serial Monitor at 115200 baud.
Repeat with MINIMAL and FULL selected through tinycbor_user_config.h.
The sketch tests nested text, too-deep input, map lookup and (if enabled)
extended validation of nested text and tags. It uses two canary patterns
with interrupts disabled, a guard below the current SP, and no allocation
or serial output in the measured interval. The output is an observed
lower bound for the selected vectors (coincident stack data may match a
canary), not a proof that no deeper path exists. It does not measure the
interrupt or caller margin. The sketch refuses to run with insufficient
free SRAM, and is restricted to the ATmega328P at budget <= 8.

Actual hardware measurements still need to be recorded, including the
PinBridge application with its own buffers, protocol processing and
interrupts. The MINIMAL PinBridge 0.0.2 build uses 17,200 bytes flash and
847 bytes static SRAM, leaving 1,201 bytes for heap plus stack before
application and interrupt frames. The 295-byte probe bound indicates why
MINIMAL is appropriate, but does not prove the complete application fits
under all workloads.

## Regression results

- All eight supported AVR configuration builds and four negative builds
  passed with Arduino CLI 1.6.1 / AVR Boards 1.8.8.
- Native configuration/override/link-mismatch tests, wrapper and core
  boundary tests passed. Boundary tests were also compiled into the
  on-device configuration sketch. Native FULL and MINIMAL-plus-wrappers
  tests passed with address and undefined-behaviour sanitizers.
- PinBridge compiled against the directly installed library and passed 43
  wire transactions and 10,000 malformed-input trials with address and
  undefined-behaviour sanitizers. Leak detection was disabled in the
  execution environment. The historical staged native core path was used
  for the controller runtime test.
- Watermark sketches compiled in both profiles. No physical Nano was
  connected for this analysis; their serial measurements and the
  AVR-specific 16-bit runtime tests have not been executed.
- The complete upstream CMake suite and non-AVR Arduino targets remain
  untested in this milestone.
