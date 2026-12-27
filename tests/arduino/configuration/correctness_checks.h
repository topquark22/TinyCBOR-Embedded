#ifndef TINYCBOR_CORRECTNESS_CHECKS_H
#define TINYCBOR_CORRECTNESS_CHECKS_H

#include <limits.h>
#include <cbor.h>
#include <tinycbor.h>

#define CHECK(condition) do { if (!(condition)) return false; } while (0)

static bool checkCoreBoundaries() {
  uint8_t buffer[4] = {0xaa, 0xbb, 0xcc, 0xdd};
  CborEncoder encoder;
  CborParser parser;
  CborValue value;

  // The length exceeds signed ptrdiff_t on the classic Nano. It must never
  // be passed to memcpy; the supplied output buffer is deliberately tiny.
  const size_t large = (size_t)PTRDIFF_MAX + 1;
  cbor_encoder_init(&encoder, buffer + 1, 1, 0);
  CHECK(cbor_encode_raw(&encoder, buffer, large) == CborErrorOutOfMemory);
  CHECK(cbor_encoder_get_extra_bytes_needed(&encoder) == large - 1);
  CHECK(buffer[0] == 0xaa && buffer[1] == 0xbb && buffer[2] == 0xcc);
  CHECK(cbor_encode_raw(&encoder, buffer, SIZE_MAX) == CborErrorDataTooLarge);
  CHECK(cbor_encoder_get_extra_bytes_needed(&encoder) == SIZE_MAX);
  CHECK(cbor_encode_uint(&encoder, 1) == CborErrorDataTooLarge);

  cbor_encoder_init(&encoder, buffer, 0, 0);
  CHECK(cbor_encode_raw(&encoder, buffer, SIZE_MAX) == CborErrorOutOfMemory);
  CHECK(cbor_encoder_get_extra_bytes_needed(&encoder) == SIZE_MAX);
  CHECK(cbor_encode_uint(&encoder, 1) == CborErrorDataTooLarge);

  cbor_encoder_init(&encoder, buffer, 1, 0);
  CHECK(cbor_encode_byte_string(&encoder, buffer, SIZE_MAX) == CborErrorDataTooLarge);

  const uint8_t intOver[] = {0x3b, 0x80, 0, 0, 0, 0, 0, 0, 0};
  int64_t integer;
  CHECK(cbor_parser_init(intOver, sizeof(intOver), 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_get_int64_checked(&value, &integer) == CborErrorDataTooLarge);
  CHECK(cbor_value_get_int64(&value, &integer) == CborNoError && integer == INT64_MAX);

  const uint8_t tooLong[] = {0x5a, 0, 1, 0, 0};
  CHECK(cbor_parser_init(tooLong, sizeof(tooLong), 0, &parser, &value) == CborNoError);
#if SIZE_MAX == UINT16_MAX
  size_t length;
  CHECK(cbor_value_get_string_length(&value, &length) == CborErrorDataTooLarge);
  CHECK(cbor_value_validate_basic(&value) == CborErrorDataTooLarge);
  const uint8_t maxLength[] = {0x59, 0xff, 0xff};
  CHECK(cbor_parser_init(maxLength, sizeof(maxLength), 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate_basic(&value) == CborErrorDataTooLarge);
#else
  CHECK(cbor_value_validate_basic(&value) == CborErrorUnexpectedEOF);
#endif

  const uint8_t malformedTag[] = {0xc0, 0x62, 'a'};
  CHECK(cbor_parser_init(malformedTag, sizeof(malformedTag), 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate_basic(&value) == CborErrorUnexpectedEOF);

  uint8_t nested[TINYCBOR_MAX_RECURSIONS + 2];
  memset(nested, 0x81, sizeof(nested));
  nested[sizeof(nested) - 2] = 0;
  CHECK(cbor_parser_init(nested, sizeof(nested)-1, 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate_basic(&value) == CborNoError);
#if TINYCBOR_ENABLE_VALIDATION
  CHECK(cbor_value_validate(&value, CborValidateCompleteData) == CborNoError);
#endif
  nested[sizeof(nested)-2] = 0x81;
  nested[sizeof(nested)-1] = 0;
  CHECK(cbor_parser_init(nested, sizeof(nested), 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate_basic(&value) == CborErrorNestingTooDeep);
#if TINYCBOR_ENABLE_VALIDATION
  CHECK(cbor_value_validate(&value, CborValidateCompleteData) == CborErrorNestingTooDeep);
  memset(nested, 0xc0, sizeof(nested));
  nested[sizeof(nested)-2] = 0;
  CHECK(cbor_parser_init(nested, sizeof(nested)-1, 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate(&value, CborValidateCompleteData) == CborNoError);
  nested[sizeof(nested)-2] = 0xc0;
  nested[sizeof(nested)-1] = 0;
  CHECK(cbor_parser_init(nested, sizeof(nested), 0, &parser, &value) == CborNoError);
  CHECK(cbor_value_validate(&value, CborValidateCompleteData) == CborErrorNestingTooDeep);
#endif
  return true;
}

#if TINYCBOR_ENABLE_CPP_WRAPPERS
static bool checkWrapperBoundaries() {
  TinyCBOREncoder enc;
  TinyCBORParser parser;
  CborEncoder encoders[2];
  CborValue values[2];
  uint8_t buffer[16];

  enc.init(buffer, sizeof(buffer));
  CHECK(enc.encode_null() == CborErrorInternalError);
  CHECK(enc.encode_undefined() == CborErrorInternalError);
  CHECK(enc.create_map(1) == CborErrorInternalError);
  enc.set_encoders(encoders, 0);
  enc.init(buffer, sizeof(buffer));
  CHECK(enc.encode_uint(1) == CborErrorInternalError);
  enc.set_encoders(encoders, 2);
  enc.init(buffer, 0);
  CHECK(enc.create_array(1) == CborErrorOutOfMemory);
  CHECK(enc.encode_uint(42) == CborErrorOutOfMemory);
  CHECK(enc.close_container() == CborErrorOutOfMemory);
  CHECK(enc.get_buffer_size() == 0 && enc.get_extra_bytes_needed() == 3);

  enc.init(buffer, sizeof(buffer));
  CHECK(enc.encode_tag(UINT64_MAX) == CborNoError);
  CHECK(enc.encode_uint(1) == CborNoError);
  CHECK(parser.init(buffer, enc.get_buffer_size(), 0) == CborErrorInternalError);
  CHECK(parser.get_value() == nullptr && parser.get_type() == CborInvalidType);
  CHECK(parser.get_uint64() == 0 && parser.get_error() == CborErrorInternalError);
  parser.set_values(values, 2);
  CHECK(parser.init(buffer, enc.get_buffer_size(), 0) == CborNoError);
  CHECK(parser.get_uint64() == 0 && parser.get_error() == CborErrorIllegalType);
  CHECK(parser.is_tag() && parser.get_error() == CborErrorIllegalType);
  CHECK(parser.get_tag() == UINT64_MAX && parser.get_error() == CborNoError);
  CHECK(parser.get_uint64() == 1 && parser.at_end_of_data());
  CHECK(parser.advance_fixed() == CborErrorAdvancePastEOF);
  CHECK(parser.at_end_of_data() && parser.get_error() == CborErrorAdvancePastEOF);

  const uint8_t truncated[] = {0x1b, 0};
  CHECK(parser.init(truncated, sizeof(truncated), 0) == CborErrorUnexpectedEOF);
  CHECK(!parser.is_valid() && parser.get_error() == CborErrorUnexpectedEOF);
  CHECK(parser.advance() == CborErrorInternalError);

  const uint8_t truncatedArray[] = {0x82, 1, 0x1b};
  CHECK(parser.init(truncatedArray, sizeof(truncatedArray), 0) == CborNoError);
  CHECK(parser.enter_container() == CborNoError);
  CHECK(parser.get_uint64() == 0 && parser.get_error() == CborErrorUnexpectedEOF);
  CHECK(parser.is_unsigned_integer() && parser.get_error() == CborErrorUnexpectedEOF);
  CHECK(parser.get_depth() == 1 && parser.get_next_byte() == truncatedArray + 1);

  const uint8_t text[] = {0x81, 0x62, 'o', 'k'};
  CHECK(parser.init(text, sizeof(text), 0) == CborNoError);
  CHECK(parser.enter_container() == CborNoError);
  CHECK(parser.advance_fixed() == CborErrorIllegalType);
  char copied[3];
  CHECK(parser.copy_text_string(copied, 1) == 0 && parser.get_error() == CborErrorOutOfMemory);
  CHECK(parser.is_text_string());
  CHECK(parser.copy_text_string(copied, sizeof(copied)) == 2 && !strcmp(copied, "ok"));
  CHECK(parser.leave_container() == CborNoError && parser.at_end_of_data());

  const uint8_t negative[] = {0x20};
  CHECK(parser.init(negative, sizeof(negative), 0) == CborNoError);
  CHECK(parser.get_uint64() == 0 && parser.get_error() == CborErrorIllegalType);
  CHECK(parser.get_int() == -1 && parser.at_end_of_data());

  enc.init(buffer, sizeof(buffer));
  CHECK(enc.encode_uint((uint64_t)INT_MAX + 1) == CborNoError);
  CHECK(parser.init(buffer, enc.get_buffer_size(), 0) == CborNoError);
  CHECK(parser.get_int() == 0 && parser.get_error() == CborErrorDataTooLarge);
  CHECK(parser.get_uint64() == (uint64_t)INT_MAX + 1);
#if TINYCBOR_ENABLE_FLOAT16
  const uint8_t half[] = {0xf9, 0x3c, 0};
  uint16_t bits;
  CHECK(parser.init(half, sizeof(half), 0) == CborNoError);
  CHECK(parser.get_half_float(&bits) == CborNoError && bits == 0x3c00 && parser.at_end_of_data());
#endif
  return true;
}
#endif

#undef CHECK
#endif
