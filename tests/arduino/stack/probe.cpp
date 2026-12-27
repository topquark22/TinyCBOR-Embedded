// Keep each entry point visible to LTO so its stack frame can be measured
// separately from the caller; functions beneath it are optimized normally.
#include <cbor.h>
#include <tinycbor.h>

#define ENTRY extern "C" __attribute__((noinline, noclone, used, externally_visible))

ENTRY CborError probe_init(const uint8_t *data, size_t length, CborParser *parser, CborValue *value) {
  return cbor_parser_init(data, length, 0, parser, value);
}
ENTRY CborError probe_advance(CborValue *value) {
  return cbor_value_advance(value);
}
ENTRY CborError probe_basic(const CborValue *value) {
  return cbor_value_validate_basic(value);
}
ENTRY CborError probe_find(const CborValue *value, const char *key, CborValue *result) {
  return cbor_value_map_find_value(value, key, result);
}
ENTRY CborError probe_copy(const CborValue *value, char *buffer, size_t *length, CborValue *result) {
  return cbor_value_copy_text_string(value, buffer, length, result);
}
ENTRY CborError probe_encode(CborEncoder *encoder, uint64_t number, const uint8_t *buffer, size_t length) {
  CborError err = cbor_encode_uint(encoder, number);
  return err ? err : cbor_encode_byte_string(encoder, buffer, length);
}
ENTRY CborError probe_container(CborEncoder *encoder, CborEncoder *child, size_t size) {
  CborError err = cbor_encoder_create_map(encoder, child, size);
  return err ? err : cbor_encoder_close_container(encoder, child);
}
#if TINYCBOR_ENABLE_VALIDATION
ENTRY CborError probe_validate(const CborValue *value, uint32_t flags) {
  return cbor_value_validate(value, flags);
}
#endif
#if TINYCBOR_ENABLE_CPP_WRAPPERS
ENTRY int probe_wrapper_advance(TinyCBORParser *parser) {
  return parser->advance();
}
ENTRY int probe_wrapper_validate(TinyCBORParser *parser, uint32_t flags) {
  return parser->validate(flags);
}
#endif

// The probe is linked, not executed. A volatile selector retains all roots
// without specializing them for a particular compile-time input vector.
static volatile uint32_t selector;
static uint8_t input[64];

int main() {
  CborParser parser;
  CborValue value, next;
  CborEncoder encoder, child;
  size_t length = sizeof(input);
  CborError err = probe_init(input, length, &parser, &value);
  if (err) return err;
  cbor_encoder_init(&encoder, input, sizeof(input), 0);
  switch (selector) {
  case 0: return probe_basic(&value);
  case 1: return probe_advance(&value);
  case 2: return probe_find(&value, "key", &next);
  case 3: return probe_copy(&value, reinterpret_cast<char*>(input), &length, &next);
  case 4: return probe_encode(&encoder, selector, input, length);
  case 5: return probe_container(&encoder, &child, selector);
#if TINYCBOR_ENABLE_VALIDATION
  case 6: return probe_validate(&value, selector);
#endif
#if TINYCBOR_ENABLE_CPP_WRAPPERS
  case 7: return probe_wrapper_advance(&TinyCBOR.Parser);
  case 8: return probe_wrapper_validate(&TinyCBOR.Parser, selector);
#endif
  }
  return 0;
}
