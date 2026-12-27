#include <assert.h>
#include <cbor.h>
#include <cborjson.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE)
#error Expected the Arduino configuration
#endif

static void floats(void) {
  uint8_t buffer[16];
  CborEncoder encoder;
  CborParser parser;
  CborValue value;
  (void)parser;
  (void)value;
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
#if TINYCBOR_ENABLE_FLOAT16
  /* Every binary16 value exactly round-trips through binary32 except NaNs,
   * which are intentionally encoded in their canonical representation. */
  for (unsigned long i = 0; i <= 0xffffUL; ++i) {
    const uint8_t half[] = {0xf9, (uint8_t)(i >> 8), (uint8_t)i};
    assert(cbor_parser_init(half, sizeof(half), 0, &parser, &value) == CborNoError);
    float decoded;
    assert(cbor_value_get_half_float_as_float(&value, &decoded) == CborNoError);
    cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
    assert(cbor_encode_float_as_half_float(&encoder, decoded) == CborNoError);
    unsigned result = (unsigned)buffer[1] << 8 | buffer[2];
    assert(result == (((i & 0x7c00) == 0x7c00 && (i & 0x3ff)) ? 0x7e00 : i));
  }
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
  assert(cbor_encode_float_as_half_float(&encoder, 1.00048828125f) == CborNoError);
  assert(buffer[1] == 0x3c && buffer[2] == 0);
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
  assert(cbor_encode_float_as_half_float(&encoder, 1.00146484375f) == CborNoError);
  assert(buffer[1] == 0x3c && buffer[2] == 2);
#else
  assert(cbor_encode_floating_point(&encoder, CborHalfFloatType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encoder_get_buffer_size(&encoder, buffer) == 0);
#endif

  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
#if TINYCBOR_ENABLE_FLOAT32
  assert(cbor_encode_float(&encoder, 1.25f) == CborNoError);
  assert(buffer[0] == 0xfa && buffer[1] == 0x3f && buffer[2] == 0xa0);
  assert(cbor_parser_init(buffer, 5, 0, &parser, &value) == CborNoError);
  float single;
  assert(cbor_value_get_float(&value, &single) == CborNoError && single == 1.25f);
#else
  assert(cbor_encode_floating_point(&encoder, CborFloatType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encoder_get_buffer_size(&encoder, buffer) == 0);
#endif
  cbor_encoder_init(&encoder, buffer, sizeof(buffer), 0);
#if TINYCBOR_ENABLE_FLOAT64
  assert(cbor_encode_double(&encoder, 1.25) == CborNoError);
  assert(buffer[0] == 0xfb && buffer[1] == 0x3f && buffer[2] == 0xf4);
  assert(cbor_parser_init(buffer, 9, 0, &parser, &value) == CborNoError);
  double number;
  assert(cbor_value_get_double(&value, &number) == CborNoError && number == 1.25);
#else
  assert(cbor_encode_floating_point(&encoder, CborDoubleType, NULL) == CborErrorUnsupportedType);
  assert(cbor_encoder_get_buffer_size(&encoder, buffer) == 0);
#endif
}

static void recursions(void) {
  uint8_t nested[TINYCBOR_MAX_RECURSIONS + 2];
  memset(nested, 0x81, sizeof(nested));
  CborParser parser;
  CborValue value;
  nested[sizeof(nested) - 2] = 0;
  assert(cbor_parser_init(nested, sizeof(nested) - 1, 0, &parser, &value) == CborNoError);
  assert(cbor_value_validate_basic(&value) == CborNoError);
  nested[sizeof(nested) - 2] = 0x81;
  nested[sizeof(nested) - 1] = 0;
  assert(cbor_parser_init(nested, sizeof(nested), 0, &parser, &value) == CborNoError);
  assert(cbor_value_validate_basic(&value) == CborErrorNestingTooDeep);
}

#if TINYCBOR_ENABLE_EXTERNAL_IO
typedef struct {
  uint8_t bytes[32];
  size_t pos, len;
} ExternalBuffer;
static CborError write_bytes(void *token, const void *data, size_t size, CborEncoderAppendType type) {
  ExternalBuffer *b = token;
  (void)type;
  if (size > sizeof(b->bytes) - b->len) return CborErrorOutOfMemory;
  memcpy(b->bytes + b->len, data, size);
  b->len += size;
  return CborNoError;
}
static bool can_read(void *token, size_t len) {
  ExternalBuffer *b = token;
  return len <= b->len - b->pos;
}
static void *read_bytes(void *token, void *dst, size_t offset, size_t len) {
  ExternalBuffer *b = token;
  assert(can_read(token, offset + len));
  memcpy(dst, b->bytes + b->pos + offset, len);
  return dst;
}
static void advance_bytes(void *token, size_t len) {
  ExternalBuffer *b = token;
  assert(can_read(token, len));
  b->pos += len;
}
static CborError transfer_string(void *token, const void **dst, size_t offset, size_t len) {
  ExternalBuffer *b = token;
  if (!can_read(token, offset + len)) return CborErrorUnexpectedEOF;
  *dst = b->bytes + b->pos + offset;
  b->pos += offset + len;
  return CborNoError;
}
static void external_io(void) {
  ExternalBuffer b = {{0},0,0};
  CborEncoder e;
  cbor_encoder_init_writer(&e, write_bytes, &b);
  assert(cbor_encode_uint(&e, 300) == CborNoError);
  assert(b.len == 3 && b.bytes[0] == 0x19);
  const struct CborParserOperations ops = {can_read, read_bytes, advance_bytes, transfer_string};
  CborParser p;
  CborValue v;
  assert(cbor_parser_init_reader(&ops, &p, &v, &b) == CborNoError);
  uint64_t n;
  assert(cbor_value_get_uint64(&v, &n) == CborNoError && n == 300);
  assert(cbor_value_advance_fixed(&v) == CborNoError && b.pos == b.len);
}
#endif

#if TINYCBOR_ENABLE_PRETTY
static CborError stream(void *token, const char *format, ...) {
  va_list args;
  va_start(args, format);
  int result = vfprintf((FILE *)token, format, args);
  va_end(args);
  return result < 0 ? CborErrorIO : CborNoError;
}
#endif

static void optional(void) {
  CborParser parser;
  CborValue value;
  const uint8_t text[] = {0x62, 'o', 'k'};
  assert(cbor_parser_init(text, sizeof(text), 0, &parser, &value) == CborNoError);
#if TINYCBOR_ENABLE_HEAP
  char *copy;
  size_t len;
  assert(cbor_value_dup_text_string(&value, &copy, &len, NULL) == CborNoError);
  assert(len == 2 && strcmp(copy, "ok") == 0);
  free(copy);
#endif
#if TINYCBOR_ENABLE_VALIDATION
  assert(cbor_value_validate(&value, CborValidateUtf8 | CborValidateCompleteData) == CborNoError);
  const uint8_t malformed[] = {0x61, 0xff};
  assert(cbor_parser_init(malformed, sizeof(malformed), 0, &parser, &value) == CborNoError);
  assert(cbor_value_validate(&value, CborValidateUtf8) == CborErrorInvalidUtf8TextString);
  const uint8_t extra[] = {0,0};
  assert(cbor_parser_init(extra,sizeof(extra),0,&parser,&value) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateCompleteData) == CborErrorGarbageAtEnd);
  const uint8_t half[] = {0xf9,0x3c,0}, single[] = {0xfa,0x3f,0x80,0,0},
      dbl[] = {0xfb,0x3f,0xf0,0,0,0,0,0,0};
  assert(cbor_parser_init(half,sizeof(half),0,&parser,&value) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateBasic) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateFiniteFloatingPoint) == (TINYCBOR_ENABLE_FLOAT16 ? CborNoError : CborErrorUnsupportedType));
  assert(cbor_parser_init(single,sizeof(single),0,&parser,&value) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateBasic) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateFiniteFloatingPoint) == (TINYCBOR_ENABLE_FLOAT32 ? CborNoError : CborErrorUnsupportedType));
  assert(cbor_parser_init(dbl,sizeof(dbl),0,&parser,&value) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateBasic) == CborNoError);
  assert(cbor_value_validate(&value,CborValidateFiniteFloatingPoint) == (TINYCBOR_ENABLE_FLOAT64 ? CborNoError : CborErrorUnsupportedType));
#endif
#if TINYCBOR_ENABLE_PRETTY
  FILE *out = tmpfile();
  assert(out);
  assert(cbor_parser_init(text,sizeof(text),0,&parser,&value) == CborNoError);
  assert(cbor_value_to_pretty_stream(stream,out,&value,0) == CborNoError);
  char rendered[16] = {0};
  rewind(out);
  assert(fread(rendered,1,4,out) == 4 && strcmp(rendered,"\"ok\"") == 0);
  fclose(out);
#if !TINYCBOR_ENABLE_FLOAT64
  const uint8_t dblPretty[] = {0xfb,0,0,0,0,0,0,0,0};
  assert(cbor_parser_init(dblPretty,sizeof(dblPretty),0,&parser,&value) == CborNoError);
  out = tmpfile();
  assert(out && cbor_value_to_pretty_stream(stream,out,&value,0) == CborErrorUnsupportedType);
  fclose(out);
#endif
#endif
#if TINYCBOR_ENABLE_STDIO
  FILE *pretty = tmpfile();
  assert(pretty);
  assert(cbor_parser_init(text,sizeof(text),0,&parser,&value) == CborNoError);
  assert(cbor_value_to_pretty(pretty,&value) == CborNoError);
  fclose(pretty);
#endif
#if TINYCBOR_ENABLE_JSON
  FILE *json = tmpfile();
  assert(json);
  assert(cbor_parser_init(text,sizeof(text),0,&parser,&value) == CborNoError);
  assert(cbor_value_to_json(json,&value,CborConvertDefaultFlags) == CborNoError);
  char renderedJson[16] = {0};
  rewind(json);
  assert(fread(renderedJson,1,4,json) == 4 && strcmp(renderedJson,"\"ok\"") == 0);
  fclose(json);
#if !TINYCBOR_ENABLE_FLOAT64
  const uint8_t dblJson[] = {0xfb,0,0,0,0,0,0,0,0};
  assert(cbor_parser_init(dblJson,sizeof(dblJson),0,&parser,&value) == CborNoError);
  json = tmpfile();
  assert(json && cbor_value_to_json(json,&value,CborConvertDefaultFlags) == CborErrorUnsupportedType);
  fclose(json);
#endif
#endif
}

int main(void) {
  floats();
  recursions();
  optional();
#if TINYCBOR_ENABLE_EXTERNAL_IO
  external_io();
#endif
  return 0;
}
