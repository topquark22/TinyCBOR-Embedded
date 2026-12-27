#ifndef TINYCBOR_H__
#define TINYCBOR_H__

#ifdef ARDUINO

#include <cbor.h>

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_CPP_WRAPPERS
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_JSON
#include <cborjson.h>
#endif

#ifndef TINYCBOR_MAXDEPTH
#define TINYCBOR_MAXDEPTH 4
#endif

/******************************************************
 * This conditional branch is for supporting new APIs
 * that use the arduino namespace.
 * It is assume that Arduino.h is already loaded.
 * Including this file from cpp files,
 * Arduino.h may not be loaded.
 * It it need to load Arduino.h befor including
 * this file in such case.
******************************************************/
#ifdef ARDUINO_API_VERSION
namespace arduino {
class Print;
}
#else
class Print;
#endif

class TinyCBOREncoder {
  CborEncoder *mEncoders;
  uint8_t* mBuffer;
  uint32_t mNestLevel;
  size_t mDepth;

  bool ready() const { return mBuffer != nullptr; }

public:
  TinyCBOREncoder() : mEncoders(nullptr), mBuffer(nullptr), mNestLevel(0), mDepth(0) {}
  TinyCBOREncoder(CborEncoder* encoders, size_t len) : TinyCBOREncoder() { set_encoders(encoders, len); }

  inline void set_encoders(CborEncoder* encoders, size_t len) { mEncoders = encoders; mDepth = len; mNestLevel = 0; mBuffer = nullptr; }

  inline void init(uint8_t *buffer, size_t size, int flags=0) { mNestLevel = 0; mBuffer = mEncoders && mDepth && !flags ? buffer : nullptr; if (ready()) cbor_encoder_init(&mEncoders[0], buffer, size, flags); }
  inline size_t get_buffer_size() { return ready() && mEncoders[mNestLevel].end ? cbor_encoder_get_buffer_size(&mEncoders[mNestLevel], mBuffer) : 0; }
  inline size_t get_extra_bytes_needed() { return ready() ? cbor_encoder_get_extra_bytes_needed(&mEncoders[mNestLevel]) : 0; }

  inline uint8_t* get_buffer() { return mBuffer; }

  inline int encode_int(int64_t value) { return ready() ? cbor_encode_int(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
  inline int encode_uint(uint64_t value) { return ready() ? cbor_encode_uint(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
  inline int encode_negative_int(uint64_t absolute_value) { return ready() ? cbor_encode_negative_int(&mEncoders[mNestLevel], absolute_value) : CborErrorInternalError; }
  inline int encode_byte_string(const uint8_t *string, size_t length) { return ready() ? (string || !length) ? cbor_encode_byte_string(&mEncoders[mNestLevel], string, length) : CborErrorIllegalType : CborErrorInternalError; }
  inline int encode_text_string(const char *string, size_t length) { return ready() ? (string || !length) ? cbor_encode_text_string(&mEncoders[mNestLevel], string, length) : CborErrorIllegalType : CborErrorInternalError; }
  inline int encode_text_stringz(const char *string) { return ready() ? (string) ? cbor_encode_text_stringz(&mEncoders[mNestLevel], string) : CborErrorIllegalType : CborErrorInternalError; }
  inline int encode_tag(CborTag tag) { return ready() ? cbor_encode_tag(&mEncoders[mNestLevel], tag) : CborErrorInternalError; }
  inline int encode_simple_value(uint8_t value) { return ready() ? cbor_encode_simple_value(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
  inline int encode_boolean(bool value) { return ready() ? cbor_encode_boolean(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
  inline int encode_null() { return ready() ? cbor_encode_null(&mEncoders[mNestLevel]) : CborErrorInternalError; }
  inline int encode_undefined() { return ready() ? cbor_encode_undefined(&mEncoders[mNestLevel]) : CborErrorInternalError; }
  inline int encode_floating_point(CborType fpType, const void *value) { return ready() ? cbor_encode_floating_point(&mEncoders[mNestLevel], fpType, value) : CborErrorInternalError; }
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT16
  inline int encode_half_float(const void *value) { return ready() ? (value) ? cbor_encode_half_float(&mEncoders[mNestLevel], value) : CborErrorIllegalType : CborErrorInternalError; }
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT32
  inline int encode_float(float value) { return ready() ? cbor_encode_float(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT64
  inline int encode_double(double value) { return ready() ? cbor_encode_double(&mEncoders[mNestLevel], value) : CborErrorInternalError; }
#endif

  int create_array(size_t length);
  int create_map(size_t length);
  int close_container();
};

class TinyCBORParser {
  CborParser mParser;
  CborValue *mValues;
  uint32_t mNestLevel;
  CborError mError;
  size_t mDepth;
  bool mIsMapKey;
  bool mReady;

  inline CborError _set_err(CborError err) { mError = err; return err; }
  inline bool has_value() const {
    return mReady && !cbor_value_at_end(&mValues[mNestLevel]) && cbor_value_is_valid(&mValues[mNestLevel]);
  }
  inline bool require_value(CborType type = CborInvalidType) {
    if (!mReady) return _set_err(CborErrorInternalError), false;
    if (cbor_value_at_end(&mValues[mNestLevel])) return _set_err(CborErrorAdvancePastEOF), false;
    if (!has_value() || (type != CborInvalidType && cbor_value_get_type(&mValues[mNestLevel]) != type))
      return _set_err(CborErrorIllegalType), false;
    return true;
  }
  inline CborError commit_advance(CborError err, const CborValue &next) {
    if (!err) {
      mValues[mNestLevel] = next;
      set_ismapkey();
    }
    return _set_err(err);
  }
  inline CborError _set_err_advfix(CborError err) {
    return err ? _set_err(err) : static_cast<CborError>(advance_fixed());
  }
  inline void set_ismapkey() {
    mIsMapKey = mNestLevel != 0 && !cbor_value_at_end(&mValues[mNestLevel])
        && cbor_value_is_map(&mValues[mNestLevel-1])
        && !(mValues[mNestLevel].flags & CborIteratorFlag_NextIsMapKey);
  }

public:
  TinyCBORParser() : mParser(), mValues(nullptr), mNestLevel(0), mError(CborNoError), mDepth(0), mIsMapKey(false), mReady(false) {}
  TinyCBORParser(CborValue* values, size_t len) : TinyCBORParser() { set_values(values, len); }

  inline void set_values(CborValue* values, size_t len) { mValues = values; mDepth = len; mNestLevel = 0; mIsMapKey = false; mReady = false; mError = CborNoError; }

  int get_error() { return mError; }
  uint32_t get_depth() { return mNestLevel; }
  bool is_key() { return mIsMapKey; }

  CborValue* get_value() { return mReady ? &mValues[mNestLevel] : nullptr; }

  bool is_in_map() { return (mReady && mNestLevel != 0 && cbor_value_is_map(&mValues[mNestLevel-1]) ); }
  bool is_in_array() { return (mReady && mNestLevel != 0 && cbor_value_is_array(&mValues[mNestLevel-1]) ); }

  inline int init(const uint8_t *buffer, size_t size, uint32_t flags) {
    mNestLevel = 0;
    mIsMapKey = false;
    mReady = false;
    if (!mValues || !mDepth || !buffer || flags) return _set_err(CborErrorInternalError);
    CborError err = cbor_parser_init(buffer, size, flags, &mParser, &mValues[0]);
    mReady = !err;
    return _set_err(err);
  }

  inline bool at_end() { return !mReady || cbor_value_at_end(&mValues[mNestLevel]); }
  inline bool at_end_of_data() { return (mNestLevel == 0) && at_end(); }
  inline bool at_end_of_container() { return (mNestLevel != 0) && at_end(); }

  inline const uint8_t* get_next_byte() { return mReady ? cbor_value_get_next_byte(&mValues[mNestLevel]) : nullptr; }
  inline int advance_fixed() {
    if (!require_value()) return mError;
    if (is_container() || is_text_string() || is_byte_string()) return _set_err(CborErrorIllegalType);
    CborValue next = mValues[mNestLevel];
    CborError err = cbor_value_advance_fixed(&next);
    return commit_advance(err, next);
  }
  inline int advance() {
    if (!require_value()) return mError;
    CborValue next = mValues[mNestLevel];
    CborError err = cbor_value_advance(&next);
    return commit_advance(err, next);
  }

  inline int get_type() { return has_value() ? cbor_value_get_type(&mValues[mNestLevel]) : CborInvalidType; }

  inline bool is_integer() { return has_value() && cbor_value_is_integer(&mValues[mNestLevel]); }
  inline bool is_unsigned_integer() { return has_value() && cbor_value_is_unsigned_integer(&mValues[mNestLevel]); }
  inline bool is_negative_integer() { return has_value() && cbor_value_is_negative_integer(&mValues[mNestLevel]); }
  inline bool is_byte_string() { return has_value() && cbor_value_is_byte_string(&mValues[mNestLevel]); }
  inline bool is_text_string() { return has_value() && cbor_value_is_text_string(&mValues[mNestLevel]); }
  inline bool is_container() { return has_value() && cbor_value_is_container(&mValues[mNestLevel]); }
  inline bool is_array() { return has_value() && cbor_value_is_array(&mValues[mNestLevel]); }
  inline bool is_map() { return has_value() && cbor_value_is_map(&mValues[mNestLevel]); }
  inline bool is_tag() { return has_value() && cbor_value_is_tag(&mValues[mNestLevel]); }
  inline bool is_simple_type() { return has_value() && cbor_value_is_simple_type(&mValues[mNestLevel]); }
  inline bool is_boolean() { return has_value() && cbor_value_is_boolean(&mValues[mNestLevel]); }
  inline bool is_null() { return has_value() && cbor_value_is_null(&mValues[mNestLevel]); }
  inline bool is_undefined() { return has_value() && cbor_value_is_undefined(&mValues[mNestLevel]); }
  inline bool is_half_float() { return has_value() && cbor_value_is_half_float(&mValues[mNestLevel]); }
  inline bool is_float() { return has_value() && cbor_value_is_float(&mValues[mNestLevel]); }
  inline bool is_double() { return has_value() && cbor_value_is_double(&mValues[mNestLevel]); }
  inline bool is_length_known() { return has_value() && cbor_value_is_length_known(&mValues[mNestLevel]); }
  inline bool is_valid() { return has_value() && cbor_value_is_valid(&mValues[mNestLevel]); }

  inline int get_int() { if (!require_value(CborIntegerType)) return 0;int ret; return _set_err_advfix(cbor_value_get_int_checked(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline int get_int_checked() { if (!require_value(CborIntegerType)) return 0;int ret; return _set_err_advfix(cbor_value_get_int_checked(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline int64_t get_int64() { if (!require_value(CborIntegerType)) return 0;int64_t ret; return _set_err_advfix(cbor_value_get_int64_checked(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline int64_t get_int64_checked() { if (!require_value(CborIntegerType)) return 0;int64_t ret; return _set_err_advfix(cbor_value_get_int64_checked(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline uint64_t get_uint64() { if (!require_value(CborIntegerType)) return 0; if (!is_unsigned_integer()) return _set_err(CborErrorIllegalType), 0;uint64_t ret; return _set_err_advfix(cbor_value_get_uint64(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline uint64_t get_raw_integer() { if (!require_value(CborIntegerType)) return 0;uint64_t ret; return _set_err_advfix(cbor_value_get_raw_integer(&mValues[mNestLevel], &ret)) ? 0 : ret; }

  inline size_t copy_text_string(char *buf, size_t len) {
    if (!require_value(CborTextStringType)) return 0;
    if (!buf) return _set_err(CborErrorIllegalType), 0;
    CborValue next;
    CborError err = cbor_value_copy_text_string(&mValues[mNestLevel], buf, &len, &next);
    return commit_advance(err, next) ? 0 : len;
  }
  inline size_t copy_byte_string(uint8_t *buf, size_t len) {
    if (!require_value(CborByteStringType)) return 0;
    if (!buf) return _set_err(CborErrorIllegalType), 0;
    CborValue next;
    CborError err = cbor_value_copy_byte_string(&mValues[mNestLevel], buf, &len, &next);
    return commit_advance(err, next) ? 0 : len;
  }
  inline size_t get_string_length() { if (!require_value()) return 0; if (!is_text_string() && !is_byte_string()) return _set_err(CborErrorIllegalType), 0; size_t len; return _set_err(cbor_value_get_string_length(&mValues[mNestLevel], &len)) ? 0 : len; }
  inline bool text_string_equals(const char *string) { if (!require_value()) return false; if (!string) return _set_err(CborErrorIllegalType), false; bool ret; return _set_err(cbor_value_text_string_equals(&mValues[mNestLevel], string, &ret)) ? 0 : ret; }

  inline CborTag get_tag() { if (!require_value(CborTagType)) return 0;CborTag ret; return _set_err_advfix(cbor_value_get_tag(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline int skip_tag() {
    if (!require_value()) return mError;
    CborValue next = mValues[mNestLevel];
    CborError err = cbor_value_skip_tag(&next);
    return commit_advance(err, next);
  }

  inline bool get_boolean() { if (!require_value(CborBooleanType)) return 0;bool ret; return _set_err_advfix(cbor_value_get_boolean(&mValues[mNestLevel], &ret)) ? 0 : ret; }
  inline uint8_t get_simple_type() { if (!require_value(CborSimpleType)) return 0;uint8_t ret; return _set_err_advfix(cbor_value_get_simple_type(&mValues[mNestLevel], &ret)) ? 0 : ret; }

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT16
  inline int get_half_float(void *ret) { if (!require_value(CborHalfFloatType)) return mError; if (!ret) return _set_err(CborErrorIllegalType); return _set_err_advfix(cbor_value_get_half_float(&mValues[mNestLevel], ret)); }
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT32
  inline float get_float() { if (!require_value(CborFloatType)) return 0;float ret; return _set_err_advfix(cbor_value_get_float(&mValues[mNestLevel], &ret)) ? 0 : ret; }
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_FLOAT64
  inline double get_double() { if (!require_value(CborDoubleType)) return 0;double ret; return _set_err_advfix(cbor_value_get_double(&mValues[mNestLevel], &ret)) ? 0 : ret; }
#endif

  int enter_container();
  int leave_container();
  inline size_t get_array_length() { if (!require_value(CborArrayType)) return 0; size_t len; return _set_err(cbor_value_get_array_length(&mValues[mNestLevel], &len)) ? 0 : len; }
  inline size_t get_map_length() { if (!require_value(CborMapType)) return 0; size_t len; return _set_err(cbor_value_get_map_length(&mValues[mNestLevel], &len)) ? 0 :len; }

  inline int validate_basic() { if (!require_value()) return mError; return _set_err(cbor_value_validate_basic(&mValues[mNestLevel])); }
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_VALIDATION
  inline int validate(uint32_t flags) { if (!require_value()) return mError; return _set_err(cbor_value_validate(&mValues[mNestLevel], flags)); }
#endif

  inline decltype(nullptr) get_null() { if (require_value(CborNullType)) advance_fixed(); return nullptr; }
  inline int skip_undefined() { return require_value(CborUndefinedType) ? advance_fixed() : mError; }

#ifdef ARDUINO_API_VERSION
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_PRETTY
  int pretty_print(arduino::Print& print, int flags=CborPrettyDefaultFlags);
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_JSON
  int to_json(arduino::Print &print, int flags=CborConvertDefaultFlags);
#endif
#else
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_PRETTY
  int pretty_print(Print& print, int flags=CborPrettyDefaultFlags);
#endif
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_JSON
  int to_json(Print &print, int flags=CborConvertDefaultFlags);
#endif
#endif
};

class TinyCBORError {
public:
  static inline const char* to_string(int err) {
    return cbor_error_string(static_cast<CborError>(err));
  }
};

typedef void (*tinycbor_init_proc)(void);

template<int MAXDEPTH>
struct TinyCBORPlaceHolder {
  tinycbor_init_proc init;
  CborEncoder encoders[MAXDEPTH];
  CborValue values[MAXDEPTH];
  TinyCBOREncoder Encoder;
  TinyCBORParser Parser;
  TinyCBORError Error;
};

extern struct TinyCBORPlaceHolder<TINYCBOR_MAXDEPTH> TinyCBOR;

#endif /* CPP_WRAPPERS */
#endif //ARDUINO

#endif //TINYCBOR_H__

