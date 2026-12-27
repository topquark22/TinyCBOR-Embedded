// Run only on a classic Nano / ATmega328P. This measures observed stack
// high-water use for specific vectors, not a proof of the worst case.
#include <Arduino.h>
#include <cbor.h>
#include <avr/io.h>
#include <avr/interrupt.h>

#if !defined(__AVR_ATmega328P__) || TINYCBOR_MAX_RECURSIONS > 8
#error This probe requires an ATmega328P and a recursion budget of at most 8
#endif

extern char __heap_start;
extern char *__brkval;

static uint8_t input[TINYCBOR_MAX_RECURSIONS + 24];
static CborParser parser;
static CborValue value, found;

enum Operation { Advance, Basic, Find, Extended };

static __attribute__((noinline, noclone)) CborError run(Operation op) {
  switch (op) {
  case Advance: return cbor_value_advance(&value);
  case Basic: return cbor_value_validate_basic(&value);
  case Find: return cbor_value_map_find_value(&value, "key", &found);
#if TINYCBOR_ENABLE_VALIDATION
  case Extended: return cbor_value_validate(&value, CborValidateUtf8 | CborValidateCompleteData);
#endif
  default: return CborErrorUnsupportedType;
  }
}

static void measure(const __FlashStringHelper *name, Operation op, size_t length, CborError expected) {
  uint16_t maximum = 0;
  bool passed = true;
  for (uint8_t trial = 0; trial < 2; ++trial) {
    if (cbor_parser_init(input, length, 0, &parser, &value)) {
      passed = false;
      break;
    }

    // No interrupts, allocation or serial I/O while painting/measuring.
    uint8_t status = SREG;
    cli();
    uintptr_t bottom = reinterpret_cast<uintptr_t>(__brkval ? __brkval : &__heap_start);
    uintptr_t top = SP;
    // A guard leaves the current frame/stack pointer untouched.
    if (top <= bottom || top - bottom < 1000) {
      SREG = status;
      Serial.println(F("Insufficient free SRAM for watermark probe"));
      return;
    }
    uintptr_t limit = top - 16;
    uint8_t pattern = trial ? 0x5a : 0xa5;
    for (uintptr_t p = bottom; p < limit; ++p)
      *reinterpret_cast<volatile uint8_t*>(p) = pattern;
    CborError err = run(op);
    uintptr_t p = bottom;
    while (p < limit && *reinterpret_cast<volatile uint8_t*>(p) == pattern)
      ++p;
    uint16_t used = p == limit ? 0 : top - p;
    SREG = status;
    if (used > maximum) maximum = used;
    // If the entire free region was touched, do not claim a useful result.
    passed &= err == expected && p != bottom;
  }
  Serial.print(name);
  Serial.print(F(": "));
  Serial.print(maximum);
  Serial.println(passed ? F(" bytes observed (PASS)") : F(" bytes observed (FAIL)"));
}

// N nested one-element arrays, ending in a multi-byte length text string.
static size_t nested(size_t start, size_t depth) {
  while (depth--) input[start++] = 0x81;
  input[start++] = 0x79;
  input[start++] = 0;
  input[start++] = 4;
  for (uint8_t i = 0; i < 4; ++i) input[start++] = 'a' + i;
  return start;
}

void setup() {
  Serial.begin(115200);
  size_t length = nested(0, TINYCBOR_MAX_RECURSIONS);
  measure(F("Advance nested text"), Advance, length, CborNoError);
  measure(F("Basic nested text"), Basic, length, CborNoError);
#if TINYCBOR_ENABLE_VALIDATION
  measure(F("Extended nested text"), Extended, length, CborNoError);
  // Tags consume extended-validation budget as well as containers.
  memset(input, 0xc0, TINYCBOR_MAX_RECURSIONS);
  input[TINYCBOR_MAX_RECURSIONS] = 0;
  measure(F("Extended nested tags"), Extended, TINYCBOR_MAX_RECURSIONS + 1, CborNoError);
#endif
  length = nested(0, TINYCBOR_MAX_RECURSIONS + 1);
  measure(F("Basic too deep"), Basic, length, CborErrorNestingTooDeep);
#if TINYCBOR_ENABLE_VALIDATION
  measure(F("Extended too deep"), Extended, length, CborErrorNestingTooDeep);
#endif

  // Look up the second key, skipping a maximally nested first value.
  const uint8_t prefix[] = {0xa2, 0x64, 's', 'k', 'i', 'p'};
  memcpy(input, prefix, sizeof(prefix));
  length = nested(sizeof(prefix), TINYCBOR_MAX_RECURSIONS);
  const uint8_t suffix[] = {0x63, 'k', 'e', 'y', 1};
  memcpy(input + length, suffix, sizeof(suffix));
  measure(F("Map lookup"), Find, length + sizeof(suffix), CborNoError);
}

void loop() {
}
