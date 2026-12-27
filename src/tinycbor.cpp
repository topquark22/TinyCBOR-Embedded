#ifdef ARDUINO
#include "arduino/tinycbor_config.h"
#endif

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_CPP_WRAPPERS
#include <Arduino.h>
#include <tinycbor.h>
#include <stdarg.h>
#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_JSON
#include <cborjson.h>
#include <stdlib.h>
#endif

#ifdef ARDUINO
static void tinycbor_initializer() {
  TinyCBOR.Encoder.set_encoders(TinyCBOR.encoders, (sizeof(TinyCBOR.encoders)/sizeof(TinyCBOR.encoders[0])) );
  TinyCBOR.Parser.set_values(TinyCBOR.values, (sizeof(TinyCBOR.values)/sizeof(TinyCBOR.values[0])) );
};

struct TinyCBORPlaceHolder<TINYCBOR_MAXDEPTH> TinyCBOR = { tinycbor_initializer, {}, {}, {}, {}, {} };

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_PRETTY
static CborError print_printf(void *out, const char *format, ...)
{
#ifdef ARDUINO_API_VERSION
  arduino::Print* print = reinterpret_cast<arduino::Print*>(out);
#else
  Print* print = reinterpret_cast<Print*>(out);
#endif

  char buf[256];
  int len;

  va_list ap;
  va_start(ap, format);

  len = vsnprintf(buf, sizeof(buf), format, ap);
  va_end(ap);

  if (len < 0 || (size_t)len >= sizeof(buf)) return CborErrorIO;
  return print->write(reinterpret_cast<const uint8_t*>(buf), (size_t)len) == (size_t)len
      ? CborNoError : CborErrorIO;
}
#endif

int TinyCBOREncoder::create_array(size_t length)
{
  if (!ready()) return CborErrorInternalError;
  if(mNestLevel+1 >= mDepth) return CborErrorNestingTooDeep;
  CborError err = cbor_encoder_create_array(&mEncoders[mNestLevel], &mEncoders[mNestLevel+1], length);
  if (!err || err == CborErrorOutOfMemory) mNestLevel++;
  return err;
}

int TinyCBOREncoder::create_map(size_t length)
{
  if (!ready()) return CborErrorInternalError;
  if(mNestLevel+1 >= mDepth) return CborErrorNestingTooDeep;
  CborError err = cbor_encoder_create_map(&mEncoders[mNestLevel], &mEncoders[mNestLevel+1], length);
  if (!err || err == CborErrorOutOfMemory) mNestLevel++;
  return err;
}

int TinyCBOREncoder::close_container()
{
  if (!ready() || mNestLevel == 0) return CborErrorInternalError;
  CborError err = cbor_encoder_close_container_checked(&mEncoders[mNestLevel-1], &mEncoders[mNestLevel]);
  mNestLevel--;
  return err;
}

int TinyCBORParser::enter_container()
{
  if (!require_value()) return mError;
  if(mNestLevel+1 >= mDepth) { return _set_err(CborErrorNestingTooDeep); }
  if (!cbor_value_is_container(&mValues[mNestLevel])) return _set_err(CborErrorIllegalType);
  CborError ret = cbor_value_enter_container(&mValues[mNestLevel], &mValues[mNestLevel+1]);
  if (!ret) {
    mNestLevel++;
    set_ismapkey();
  }
  return _set_err(ret);
}

int TinyCBORParser::leave_container()
{
  if (!mReady || mNestLevel == 0) { return _set_err(CborErrorInternalError); }
  if (!cbor_value_at_end(&mValues[mNestLevel])) return _set_err(CborErrorIllegalType);
  CborValue parent = mValues[mNestLevel-1];
  CborError ret = cbor_value_leave_container(&parent, &mValues[mNestLevel]);
  if (!ret) {
    mValues[--mNestLevel] = parent;
    set_ismapkey();
  }
  return _set_err(ret);
}

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_PRETTY
#ifdef ARDUINO_API_VERSION
int TinyCBORParser::pretty_print(arduino::Print& print, int flags)
#else
int TinyCBORParser::pretty_print(Print& print, int flags)
#endif
{
  if (!require_value()) return mError;
  CborValue next = mValues[mNestLevel];
  CborError err = cbor_value_to_pretty_stream(print_printf, &print, &next, flags);
  return commit_advance(err, next);
}
#endif

#if !defined(TINYCBOR_ARDUINO_CONFIG_ACTIVE) || TINYCBOR_ENABLE_JSON
#ifdef ARDUINO_API_VERSION
int TinyCBORParser::to_json(arduino::Print& print, int flags)
#else
int TinyCBORParser::to_json(Print& print, int flags)
#endif
{
  /* The initial JSON backend is FILE-based. This path is only enabled on
   * the hosted test target, which provides open_memstream. */
  if (!require_value()) return mError;
  CborValue next = mValues[mNestLevel];
  char *buffer = nullptr;
  size_t len = 0;
  FILE *out = open_memstream(&buffer, &len);
  if (!out) return _set_err(CborErrorIO);
  CborError err = cbor_value_to_json_advance(out, &next, flags);
  if (fclose(out) != 0 && !err) err = CborErrorIO;
  if (!err && print.write(reinterpret_cast<const uint8_t*>(buffer), len) != len) err = CborErrorIO;
  free(buffer);
  return commit_advance(err, next);
}
#endif

#endif

#endif /* CPP_WRAPPERS */
