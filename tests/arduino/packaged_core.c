#include <assert.h>
#include <cbor.h>

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_EFFECTIVE_PROFILE != TINYCBOR_PROFILE_MINIMAL || TINYCBOR_VERSION != 0x070100UL
#error Expected the installed Arduino core profile of TinyCBOR 7.1.
#endif

int main(void) {
  uint8_t buffer[16] = {0};
  CborEncoder encoder;
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
  assert(cbor_encode_floating_point(&encoder, CborHalfFloatType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encode_floating_point(&encoder, CborFloatType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encode_floating_point(&encoder, CborDoubleType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encoder_get_buffer_size(&encoder, buffer) == 0);
  assert(cbor_encode_uint(&encoder, 42) == CborNoError);
  assert(cbor_encoder_get_buffer_size(&encoder, buffer) == 2);
  assert(buffer[0] == 0x18 && buffer[1] == 42);

  const uint8_t floats[] = {
    0x83, 0xf9, 0x3c, 0x00,
    0xfa, 0x3f, 0x80, 0x00, 0x00,
    0xfb, 0x3f, 0xf0, 0, 0, 0, 0, 0, 0
  };
  CborParser parser;
  CborValue root, item;
  assert(cbor_parser_init(floats, sizeof(floats), 0, &parser, &root) == CborNoError);
  assert(cbor_value_validate_basic(&root) == CborNoError);
  assert(cbor_value_enter_container(&root, &item) == CborNoError);
  assert(cbor_value_is_half_float(&item) && cbor_value_advance(&item) == CborNoError);
  assert(cbor_value_is_float(&item) && cbor_value_advance(&item) == CborNoError);
  assert(cbor_value_is_double(&item) && cbor_value_advance(&item) == CborNoError);
  assert(cbor_value_at_end(&item));
  assert(cbor_value_leave_container(&root, &item) == CborNoError);
  assert(cbor_value_get_next_byte(&root) == floats + sizeof(floats));

  for (size_t i = 1; i < sizeof(floats); ++i) {
    CborError err = cbor_parser_init(floats, i, 0, &parser, &root);
    assert(err != CborNoError || cbor_value_validate_basic(&root) != CborNoError);
  }
  return 0;
}
