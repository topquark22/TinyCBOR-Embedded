#include <Arduino.h>
#include <tinycbor.h>
#include <stdlib.h>
#include "correctness_checks.h"

#if TINYCBOR_ENABLE_EXTERNAL_IO
struct ExternalBuffer {
  uint8_t data[8];
  size_t length, position;
};
static CborError writeBytes(void *token, const void *data, size_t size, CborEncoderAppendType type) {
  ExternalBuffer *buffer = static_cast<ExternalBuffer*>(token);
  (void)type;
  if (size > sizeof(buffer->data) - buffer->length) return CborErrorOutOfMemory;
  memcpy(buffer->data + buffer->length, data, size);
  buffer->length += size;
  return CborNoError;
}
static bool canRead(void *token, size_t len) {
  ExternalBuffer *buffer = static_cast<ExternalBuffer*>(token);
  return len <= buffer->length - buffer->position;
}
static void *readBytes(void *token, void *dst, size_t offset, size_t len) {
  ExternalBuffer *buffer = static_cast<ExternalBuffer*>(token);
  memcpy(dst, buffer->data + buffer->position + offset, len);
  return dst;
}
static void advanceBytes(void *token, size_t len) {
  static_cast<ExternalBuffer*>(token)->position += len;
}
static CborError transferString(void *token, const void **dst, size_t offset, size_t len) {
  ExternalBuffer *buffer = static_cast<ExternalBuffer*>(token);
  if (!canRead(token, offset + len)) return CborErrorUnexpectedEOF;
  *dst = buffer->data + buffer->position + offset;
  buffer->position += offset + len;
  return CborNoError;
}
#endif

static bool checkConfiguration() {
  if (!checkCoreBoundaries()) return false;
#if TINYCBOR_ENABLE_CPP_WRAPPERS
  if (!checkWrapperBoundaries()) return false;
#endif
  uint8_t buffer[32];
  CborEncoder encoder;
  CborParser parser;
  CborValue value;

  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
#if TINYCBOR_ENABLE_FLOAT16
  if (cbor_encode_float_as_half_float(&encoder, 1.5f) ||
      cbor_parser_init(buffer, cbor_encoder_get_buffer_size(&encoder, buffer), 0, &parser, &value)) return false;
  float half;
  if (cbor_value_get_half_float_as_float(&value, &half) || half != 1.5f ||
      buffer[0] != 0xf9 || buffer[1] != 0x3e || buffer[2] != 0) return false;
#else
  if (cbor_encode_floating_point(&encoder, CborHalfFloatType, nullptr) != CborErrorUnsupportedType) return false;
#endif

  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
#if TINYCBOR_ENABLE_FLOAT32
  if (cbor_encode_float(&encoder, 1.25f) ||
      cbor_parser_init(buffer, cbor_encoder_get_buffer_size(&encoder, buffer), 0, &parser, &value)) return false;
  float number;
  if (cbor_value_get_float(&value, &number) || number != 1.25f) return false;
#else
  if (cbor_encode_floating_point(&encoder, CborFloatType, nullptr) != CborErrorUnsupportedType) return false;
#endif

#if !TINYCBOR_ENABLE_FLOAT64
  if (cbor_encode_floating_point(&encoder, CborDoubleType, nullptr) != CborErrorUnsupportedType) return false;
#endif

  const uint8_t text[] = {0x62, 'o', 'k'};
  if (cbor_parser_init(text, sizeof(text), 0, &parser, &value)) return false;
#if TINYCBOR_ENABLE_VALIDATION
  if (cbor_value_validate(&value, CborValidateUtf8 | CborValidateCompleteData)) return false;
  const uint8_t malformed[] = {0x61, 0xff};
  if (cbor_parser_init(malformed, sizeof(malformed), 0, &parser, &value) ||
      cbor_value_validate(&value, CborValidateUtf8) != CborErrorInvalidUtf8TextString) return false;
  if (cbor_parser_init(text, sizeof(text), 0, &parser, &value)) return false;
#endif
#if TINYCBOR_ENABLE_HEAP
  char *copy;
  size_t len;
  if (cbor_value_dup_text_string(&value, &copy, &len, nullptr)) return false;
  bool copied = len == 2 && strcmp(copy, "ok") == 0;
  free(copy);
  if (!copied) return false;
#endif

#if TINYCBOR_ENABLE_EXTERNAL_IO
  ExternalBuffer external = {{0},0,0};
  cbor_encoder_init_writer(&encoder, writeBytes, &external);
  if (cbor_encode_uint(&encoder, 300) || external.length != 3) return false;
  const CborParserOperations ops = {canRead, readBytes, advanceBytes, transferString};
  uint64_t decoded;
  if (cbor_parser_init_reader(&ops, &parser, &value, &external) ||
      cbor_value_get_uint64(&value, &decoded) || decoded != 300 ||
      cbor_value_advance_fixed(&value) || external.position != external.length) return false;
#endif

#if TINYCBOR_ENABLE_CPP_WRAPPERS
  TinyCBOR.init();
  TinyCBOR.Encoder.init(buffer, sizeof(buffer));
  if (TinyCBOR.Encoder.create_array(1) || TinyCBOR.Encoder.encode_uint(42) ||
      TinyCBOR.Encoder.close_container()) return false;
  if (TinyCBOR.Parser.init(buffer, TinyCBOR.Encoder.get_buffer_size(), 0) ||
      TinyCBOR.Parser.enter_container() || TinyCBOR.Parser.get_uint64() != 42 ||
      TinyCBOR.Parser.get_error() || TinyCBOR.Parser.leave_container()) return false;
#endif
  return true;
}
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, checkConfiguration() ? HIGH : LOW);
}
void loop() {
}
