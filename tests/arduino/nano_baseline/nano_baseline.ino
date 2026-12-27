#include <Arduino.h>
#include <cbor.h>
#include <string.h>

static_assert(sizeof(int) == 2, "Expected an AVR 16-bit int");
static_assert(sizeof(size_t) == 2, "Expected an AVR 16-bit size_t");
static_assert(sizeof(double) == 4, "Expected AVR's 32-bit double");

static bool roundTrip() {
  uint8_t buffer[64];
  const uint64_t large = UINT64_C(0x100000001);
  const uint8_t expected[] = {
    0x84, 0x1b, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
    0x38, 0x29, 0xf5, 0x62, 0x6f, 0x6b
  };
  CborEncoder encoder, array;
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
  if (cbor_encoder_create_array(&encoder, &array, 4) ||
      cbor_encode_uint(&array, large) ||
      cbor_encode_int(&array, -42) ||
      cbor_encode_boolean(&array, true) ||
      cbor_encode_text_stringz(&array, "ok") ||
      cbor_encoder_close_container_checked(&encoder, &array)) {
    return false;
  }

  size_t length = cbor_encoder_get_buffer_size(&encoder, buffer);
  if (length != sizeof(expected) || memcmp(buffer, expected, length) != 0) {
    return false;
  }

  CborParser parser;
  CborValue root, item;
  if (cbor_parser_init(buffer, length, 0, &parser, &root) ||
      cbor_value_validate_basic(&root) ||
      !cbor_value_is_array(&root) ||
      cbor_value_enter_container(&root, &item)) {
    return false;
  }

  uint64_t unsignedValue;
  int64_t signedValue;
  bool boolValue, textMatches;
  if (!cbor_value_is_unsigned_integer(&item) ||
      cbor_value_get_uint64(&item, &unsignedValue) ||
      unsignedValue != large ||
      cbor_value_advance_fixed(&item) ||
      !cbor_value_is_negative_integer(&item) ||
      cbor_value_get_int64_checked(&item, &signedValue) ||
      signedValue != -42 ||
      cbor_value_advance_fixed(&item) ||
      !cbor_value_is_boolean(&item) ||
      cbor_value_get_boolean(&item, &boolValue) ||
      !boolValue ||
      cbor_value_advance_fixed(&item) ||
      !cbor_value_is_text_string(&item) ||
      cbor_value_text_string_equals(&item, "ok", &textMatches) ||
      !textMatches ||
      cbor_value_advance(&item) ||
      !cbor_value_at_end(&item) ||
      cbor_value_leave_container(&root, &item)) {
    return false;
  }

  return cbor_value_at_end(&root) &&
         cbor_value_get_next_byte(&root) == buffer + length;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, roundTrip() ? HIGH : LOW);
}

void loop() {
}
