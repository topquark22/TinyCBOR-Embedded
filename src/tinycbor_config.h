#ifndef TINYCBOR_CONFIG_H
#define TINYCBOR_CONFIG_H

/* Common C99/C++ configuration for an installed Arduino library.
 * Do not include Arduino.h or depend on a sketch's include order.
 */
#define TINYCBOR_ARDUINO_CONFIG_ACTIVE 1
#if defined(TINYCBOR_PROFILE_AUTO) || defined(TINYCBOR_PROFILE_FULL) || defined(TINYCBOR_PROFILE_MINIMAL)
#error "TinyCBOR: symbolic profile identifiers are read-only"
#endif
#define TINYCBOR_PROFILE_AUTO 0
#define TINYCBOR_PROFILE_FULL 1
#define TINYCBOR_PROFILE_MINIMAL 2

#if defined(TINYCBOR_EFFECTIVE_PROFILE) || defined(TINYCBOR_CAP_FLOAT16) || \
    defined(TINYCBOR_CAP_FLOAT32) || \
    defined(TINYCBOR_CAP_FLOAT64) || \
    defined(TINYCBOR_CAP_HEAP) || \
    defined(TINYCBOR_CAP_PRETTY) || \
    defined(TINYCBOR_CAP_STDIO) || \
    defined(TINYCBOR_CAP_JSON) || \
    defined(TINYCBOR_CAP_FULL_DEFAULT)
#error "TinyCBOR: effective profile and platform capabilities are read-only"
#endif

/* The bitwise numeric paths require the corresponding IEEE representation.
 * GCC/Clang supply these representation and width macros without Arduino.h.
 * Other compilers/representations are intentionally conservative.
 */
#if defined(__SIZEOF_FLOAT__) && __SIZEOF_FLOAT__ == 4 && \
    __FLT_RADIX__ == 2 && __FLT_MANT_DIG__ == 24 && __FLT_MAX_EXP__ == 128 && \
    defined(__FLOAT_WORD_ORDER__) && defined(__BYTE_ORDER__) && __FLOAT_WORD_ORDER__ == __BYTE_ORDER__
#define TINYCBOR_CAP_FLOAT32 1
#else
#define TINYCBOR_CAP_FLOAT32 0
#endif
#define TINYCBOR_CAP_FLOAT16 TINYCBOR_CAP_FLOAT32

#if defined(__SIZEOF_DOUBLE__) && __SIZEOF_DOUBLE__ == 8 && \
    __FLT_RADIX__ == 2 && __DBL_MANT_DIG__ == 53 && __DBL_MAX_EXP__ == 1024 && \
    defined(__FLOAT_WORD_ORDER__) && defined(__BYTE_ORDER__) && __FLOAT_WORD_ORDER__ == __BYTE_ORDER__
#define TINYCBOR_CAP_FLOAT64 1
#else
#define TINYCBOR_CAP_FLOAT64 0
#endif

/* AVR libc supplies allocation and callback I/O, but its standard printf
 * does not provide the complete 64-bit/float formatting this port needs.
 * FILE-based JSON also needs a working memory stream. The explicit Linux
 * host test mode exercises the hosted implementation; it does not advertise
 * any Arduino board as validated.
 */
#if defined(__linux__) && defined(TINYCBOR_CONFIG_TEST_HOST) && !defined(__AVR__)
#define TINYCBOR_CAP_HEAP 1
#define TINYCBOR_CAP_PRETTY 1
#define TINYCBOR_CAP_STDIO 1
#define TINYCBOR_CAP_JSON 1
#define TINYCBOR_CAP_FULL_DEFAULT 1
#elif defined(__AVR__)
#define TINYCBOR_CAP_HEAP 1
#define TINYCBOR_CAP_PRETTY 0
#define TINYCBOR_CAP_STDIO 0
#define TINYCBOR_CAP_JSON 0
#define TINYCBOR_CAP_FULL_DEFAULT 0
#else
#define TINYCBOR_CAP_HEAP 0
#define TINYCBOR_CAP_PRETTY 0
#define TINYCBOR_CAP_STDIO 0
#define TINYCBOR_CAP_JSON 0
#define TINYCBOR_CAP_FULL_DEFAULT 0
#endif

/* Save build-wide definitions before the local include. Conditional local
 * overrides win only when there was no build-wide definition; even an
 * unconditional redefinition with a different value must fail compilation. */
#ifdef TINYCBOR_PROFILE
enum { tinycbor_before_profile = TINYCBOR_PROFILE };
#define TINYCBOR_CHECK_profile 1
#endif
#ifdef TINYCBOR_ENABLE_FLOAT16
enum { tinycbor_before_enable_float16 = TINYCBOR_ENABLE_FLOAT16 };
#define TINYCBOR_CHECK_enable_float16 1
#endif
#ifdef TINYCBOR_ENABLE_FLOAT32
enum { tinycbor_before_enable_float32 = TINYCBOR_ENABLE_FLOAT32 };
#define TINYCBOR_CHECK_enable_float32 1
#endif
#ifdef TINYCBOR_ENABLE_FLOAT64
enum { tinycbor_before_enable_float64 = TINYCBOR_ENABLE_FLOAT64 };
#define TINYCBOR_CHECK_enable_float64 1
#endif
#ifdef TINYCBOR_ENABLE_VALIDATION
enum { tinycbor_before_enable_validation = TINYCBOR_ENABLE_VALIDATION };
#define TINYCBOR_CHECK_enable_validation 1
#endif
#ifdef TINYCBOR_ENABLE_HEAP
enum { tinycbor_before_enable_heap = TINYCBOR_ENABLE_HEAP };
#define TINYCBOR_CHECK_enable_heap 1
#endif
#ifdef TINYCBOR_ENABLE_EXTERNAL_IO
enum { tinycbor_before_enable_external_io = TINYCBOR_ENABLE_EXTERNAL_IO };
#define TINYCBOR_CHECK_enable_external_io 1
#endif
#ifdef TINYCBOR_ENABLE_PRETTY
enum { tinycbor_before_enable_pretty = TINYCBOR_ENABLE_PRETTY };
#define TINYCBOR_CHECK_enable_pretty 1
#endif
#ifdef TINYCBOR_ENABLE_STDIO
enum { tinycbor_before_enable_stdio = TINYCBOR_ENABLE_STDIO };
#define TINYCBOR_CHECK_enable_stdio 1
#endif
#ifdef TINYCBOR_ENABLE_JSON
enum { tinycbor_before_enable_json = TINYCBOR_ENABLE_JSON };
#define TINYCBOR_CHECK_enable_json 1
#endif
#ifdef TINYCBOR_ENABLE_CPP_WRAPPERS
enum { tinycbor_before_enable_cpp_wrappers = TINYCBOR_ENABLE_CPP_WRAPPERS };
#define TINYCBOR_CHECK_enable_cpp_wrappers 1
#endif
#ifdef TINYCBOR_MAX_RECURSIONS
enum { tinycbor_before_max_recursions = TINYCBOR_MAX_RECURSIONS };
#define TINYCBOR_CHECK_max_recursions 1
#endif
#ifdef TINYCBOR_MAXDEPTH
enum { tinycbor_before_maxdepth = TINYCBOR_MAXDEPTH };
#define TINYCBOR_CHECK_maxdepth 1
#endif
#ifdef TINYCBOR_CAP_FLOAT16
enum { tinycbor_before_cap_float16 = TINYCBOR_CAP_FLOAT16 };
#define TINYCBOR_CHECK_cap_float16 1
#endif
#ifdef TINYCBOR_CAP_FLOAT32
enum { tinycbor_before_cap_float32 = TINYCBOR_CAP_FLOAT32 };
#define TINYCBOR_CHECK_cap_float32 1
#endif
#ifdef TINYCBOR_CAP_FLOAT64
enum { tinycbor_before_cap_float64 = TINYCBOR_CAP_FLOAT64 };
#define TINYCBOR_CHECK_cap_float64 1
#endif
#ifdef TINYCBOR_CAP_HEAP
enum { tinycbor_before_cap_heap = TINYCBOR_CAP_HEAP };
#define TINYCBOR_CHECK_cap_heap 1
#endif
#ifdef TINYCBOR_CAP_PRETTY
enum { tinycbor_before_cap_pretty = TINYCBOR_CAP_PRETTY };
#define TINYCBOR_CHECK_cap_pretty 1
#endif
#ifdef TINYCBOR_CAP_STDIO
enum { tinycbor_before_cap_stdio = TINYCBOR_CAP_STDIO };
#define TINYCBOR_CHECK_cap_stdio 1
#endif
#ifdef TINYCBOR_CAP_JSON
enum { tinycbor_before_cap_json = TINYCBOR_CAP_JSON };
#define TINYCBOR_CHECK_cap_json 1
#endif
#ifdef TINYCBOR_CAP_FULL_DEFAULT
enum { tinycbor_before_cap_full_default = TINYCBOR_CAP_FULL_DEFAULT };
#define TINYCBOR_CHECK_cap_full_default 1
#endif

#ifdef TINYCBOR_CONFIG_HEADER
#include TINYCBOR_CONFIG_HEADER
#else
#include "tinycbor_user_config.h"
#endif

#ifdef TINYCBOR_EFFECTIVE_PROFILE
#error "TinyCBOR: TINYCBOR_EFFECTIVE_PROFILE is read-only"
#endif
#ifdef TINYCBOR_CHECK_profile
#ifndef TINYCBOR_PROFILE
#error "TinyCBOR: local configuration removed TINYCBOR_PROFILE"
#endif
typedef char tinycbor_conflict_profile[(tinycbor_before_profile == (TINYCBOR_PROFILE)) ? 1 : -1];
#undef TINYCBOR_CHECK_profile
#endif
#ifdef TINYCBOR_CHECK_enable_float16
#ifndef TINYCBOR_ENABLE_FLOAT16
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_FLOAT16"
#endif
typedef char tinycbor_conflict_enable_float16[(tinycbor_before_enable_float16 == (TINYCBOR_ENABLE_FLOAT16)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_float16
#endif
#ifdef TINYCBOR_CHECK_enable_float32
#ifndef TINYCBOR_ENABLE_FLOAT32
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_FLOAT32"
#endif
typedef char tinycbor_conflict_enable_float32[(tinycbor_before_enable_float32 == (TINYCBOR_ENABLE_FLOAT32)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_float32
#endif
#ifdef TINYCBOR_CHECK_enable_float64
#ifndef TINYCBOR_ENABLE_FLOAT64
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_FLOAT64"
#endif
typedef char tinycbor_conflict_enable_float64[(tinycbor_before_enable_float64 == (TINYCBOR_ENABLE_FLOAT64)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_float64
#endif
#ifdef TINYCBOR_CHECK_enable_validation
#ifndef TINYCBOR_ENABLE_VALIDATION
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_VALIDATION"
#endif
typedef char tinycbor_conflict_enable_validation[(tinycbor_before_enable_validation == (TINYCBOR_ENABLE_VALIDATION)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_validation
#endif
#ifdef TINYCBOR_CHECK_enable_heap
#ifndef TINYCBOR_ENABLE_HEAP
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_HEAP"
#endif
typedef char tinycbor_conflict_enable_heap[(tinycbor_before_enable_heap == (TINYCBOR_ENABLE_HEAP)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_heap
#endif
#ifdef TINYCBOR_CHECK_enable_external_io
#ifndef TINYCBOR_ENABLE_EXTERNAL_IO
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_EXTERNAL_IO"
#endif
typedef char tinycbor_conflict_enable_external_io[(tinycbor_before_enable_external_io == (TINYCBOR_ENABLE_EXTERNAL_IO)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_external_io
#endif
#ifdef TINYCBOR_CHECK_enable_pretty
#ifndef TINYCBOR_ENABLE_PRETTY
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_PRETTY"
#endif
typedef char tinycbor_conflict_enable_pretty[(tinycbor_before_enable_pretty == (TINYCBOR_ENABLE_PRETTY)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_pretty
#endif
#ifdef TINYCBOR_CHECK_enable_stdio
#ifndef TINYCBOR_ENABLE_STDIO
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_STDIO"
#endif
typedef char tinycbor_conflict_enable_stdio[(tinycbor_before_enable_stdio == (TINYCBOR_ENABLE_STDIO)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_stdio
#endif
#ifdef TINYCBOR_CHECK_enable_json
#ifndef TINYCBOR_ENABLE_JSON
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_JSON"
#endif
typedef char tinycbor_conflict_enable_json[(tinycbor_before_enable_json == (TINYCBOR_ENABLE_JSON)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_json
#endif
#ifdef TINYCBOR_CHECK_enable_cpp_wrappers
#ifndef TINYCBOR_ENABLE_CPP_WRAPPERS
#error "TinyCBOR: local configuration removed TINYCBOR_ENABLE_CPP_WRAPPERS"
#endif
typedef char tinycbor_conflict_enable_cpp_wrappers[(tinycbor_before_enable_cpp_wrappers == (TINYCBOR_ENABLE_CPP_WRAPPERS)) ? 1 : -1];
#undef TINYCBOR_CHECK_enable_cpp_wrappers
#endif
#ifdef TINYCBOR_CHECK_max_recursions
#ifndef TINYCBOR_MAX_RECURSIONS
#error "TinyCBOR: local configuration removed TINYCBOR_MAX_RECURSIONS"
#endif
typedef char tinycbor_conflict_max_recursions[(tinycbor_before_max_recursions == (TINYCBOR_MAX_RECURSIONS)) ? 1 : -1];
#undef TINYCBOR_CHECK_max_recursions
#endif
#ifdef TINYCBOR_CHECK_maxdepth
#ifndef TINYCBOR_MAXDEPTH
#error "TinyCBOR: local configuration removed TINYCBOR_MAXDEPTH"
#endif
typedef char tinycbor_conflict_maxdepth[(tinycbor_before_maxdepth == (TINYCBOR_MAXDEPTH)) ? 1 : -1];
#undef TINYCBOR_CHECK_maxdepth
#endif
#ifdef TINYCBOR_CHECK_cap_float16
#ifndef TINYCBOR_CAP_FLOAT16
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_FLOAT16"
#endif
typedef char tinycbor_conflict_cap_float16[(tinycbor_before_cap_float16 == (TINYCBOR_CAP_FLOAT16)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_float16
#endif
#ifdef TINYCBOR_CHECK_cap_float32
#ifndef TINYCBOR_CAP_FLOAT32
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_FLOAT32"
#endif
typedef char tinycbor_conflict_cap_float32[(tinycbor_before_cap_float32 == (TINYCBOR_CAP_FLOAT32)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_float32
#endif
#ifdef TINYCBOR_CHECK_cap_float64
#ifndef TINYCBOR_CAP_FLOAT64
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_FLOAT64"
#endif
typedef char tinycbor_conflict_cap_float64[(tinycbor_before_cap_float64 == (TINYCBOR_CAP_FLOAT64)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_float64
#endif
#ifdef TINYCBOR_CHECK_cap_heap
#ifndef TINYCBOR_CAP_HEAP
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_HEAP"
#endif
typedef char tinycbor_conflict_cap_heap[(tinycbor_before_cap_heap == (TINYCBOR_CAP_HEAP)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_heap
#endif
#ifdef TINYCBOR_CHECK_cap_pretty
#ifndef TINYCBOR_CAP_PRETTY
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_PRETTY"
#endif
typedef char tinycbor_conflict_cap_pretty[(tinycbor_before_cap_pretty == (TINYCBOR_CAP_PRETTY)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_pretty
#endif
#ifdef TINYCBOR_CHECK_cap_stdio
#ifndef TINYCBOR_CAP_STDIO
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_STDIO"
#endif
typedef char tinycbor_conflict_cap_stdio[(tinycbor_before_cap_stdio == (TINYCBOR_CAP_STDIO)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_stdio
#endif
#ifdef TINYCBOR_CHECK_cap_json
#ifndef TINYCBOR_CAP_JSON
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_JSON"
#endif
typedef char tinycbor_conflict_cap_json[(tinycbor_before_cap_json == (TINYCBOR_CAP_JSON)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_json
#endif
#ifdef TINYCBOR_CHECK_cap_full_default
#ifndef TINYCBOR_CAP_FULL_DEFAULT
#error "TinyCBOR: local configuration removed TINYCBOR_CAP_FULL_DEFAULT"
#endif
typedef char tinycbor_conflict_cap_full_default[(tinycbor_before_cap_full_default == (TINYCBOR_CAP_FULL_DEFAULT)) ? 1 : -1];
#undef TINYCBOR_CHECK_cap_full_default
#endif

#ifndef TINYCBOR_PROFILE
#define TINYCBOR_PROFILE TINYCBOR_PROFILE_AUTO
#endif

#define TINYCBOR_CONFIG_JOIN_(a, b) a##b
#define TINYCBOR_CONFIG_JOIN(a, b) TINYCBOR_CONFIG_JOIN_(a, b)
#define TINYCBOR_CONFIG_PROFILE_0 1
#define TINYCBOR_CONFIG_PROFILE_1 1
#define TINYCBOR_CONFIG_PROFILE_2 1
#define TINYCBOR_CONFIG_BOOL_0 1
#define TINYCBOR_CONFIG_BOOL_1 1

#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_PROFILE_, TINYCBOR_PROFILE)
#error "TinyCBOR: invalid TINYCBOR_PROFILE"
#endif
#if TINYCBOR_PROFILE == TINYCBOR_PROFILE_AUTO
#if TINYCBOR_CAP_FULL_DEFAULT
#define TINYCBOR_EFFECTIVE_PROFILE TINYCBOR_PROFILE_FULL
#else
#define TINYCBOR_EFFECTIVE_PROFILE TINYCBOR_PROFILE_MINIMAL
#endif
#else
#define TINYCBOR_EFFECTIVE_PROFILE TINYCBOR_PROFILE
#endif

/* Resolve defaults to literal 0 or 1 for the configuration link signature. */
#ifndef TINYCBOR_ENABLE_FLOAT16
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_FLOAT16
#define TINYCBOR_ENABLE_FLOAT16 1
#else
#define TINYCBOR_ENABLE_FLOAT16 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_FLOAT16)
#error "TinyCBOR: TINYCBOR_ENABLE_FLOAT16 must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_FLOAT32
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_FLOAT32
#define TINYCBOR_ENABLE_FLOAT32 1
#else
#define TINYCBOR_ENABLE_FLOAT32 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_FLOAT32)
#error "TinyCBOR: TINYCBOR_ENABLE_FLOAT32 must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_FLOAT64
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_FLOAT64
#define TINYCBOR_ENABLE_FLOAT64 1
#else
#define TINYCBOR_ENABLE_FLOAT64 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_FLOAT64)
#error "TinyCBOR: TINYCBOR_ENABLE_FLOAT64 must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_VALIDATION
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && 1
#define TINYCBOR_ENABLE_VALIDATION 1
#else
#define TINYCBOR_ENABLE_VALIDATION 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_VALIDATION)
#error "TinyCBOR: TINYCBOR_ENABLE_VALIDATION must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_HEAP
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_HEAP
#define TINYCBOR_ENABLE_HEAP 1
#else
#define TINYCBOR_ENABLE_HEAP 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_HEAP)
#error "TinyCBOR: TINYCBOR_ENABLE_HEAP must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_EXTERNAL_IO
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && 1
#define TINYCBOR_ENABLE_EXTERNAL_IO 1
#else
#define TINYCBOR_ENABLE_EXTERNAL_IO 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_EXTERNAL_IO)
#error "TinyCBOR: TINYCBOR_ENABLE_EXTERNAL_IO must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_PRETTY
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_PRETTY
#define TINYCBOR_ENABLE_PRETTY 1
#else
#define TINYCBOR_ENABLE_PRETTY 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_PRETTY)
#error "TinyCBOR: TINYCBOR_ENABLE_PRETTY must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_STDIO
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_STDIO
#define TINYCBOR_ENABLE_STDIO 1
#else
#define TINYCBOR_ENABLE_STDIO 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_STDIO)
#error "TinyCBOR: TINYCBOR_ENABLE_STDIO must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_JSON
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && TINYCBOR_CAP_JSON
#define TINYCBOR_ENABLE_JSON 1
#else
#define TINYCBOR_ENABLE_JSON 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_JSON)
#error "TinyCBOR: TINYCBOR_ENABLE_JSON must be 0 or 1"
#endif

#ifndef TINYCBOR_ENABLE_CPP_WRAPPERS
#if TINYCBOR_EFFECTIVE_PROFILE == TINYCBOR_PROFILE_FULL && 1
#define TINYCBOR_ENABLE_CPP_WRAPPERS 1
#else
#define TINYCBOR_ENABLE_CPP_WRAPPERS 0
#endif
#endif
#if !TINYCBOR_CONFIG_JOIN(TINYCBOR_CONFIG_BOOL_, TINYCBOR_ENABLE_CPP_WRAPPERS)
#error "TinyCBOR: TINYCBOR_ENABLE_CPP_WRAPPERS must be 0 or 1"
#endif

#if TINYCBOR_ENABLE_FLOAT16 && !TINYCBOR_CAP_FLOAT16
#error "TinyCBOR: FLOAT16 is not supported by this target"
#endif
#if TINYCBOR_ENABLE_FLOAT32 && !TINYCBOR_CAP_FLOAT32
#error "TinyCBOR: FLOAT32 is not supported by this target"
#endif
#if TINYCBOR_ENABLE_FLOAT64 && !TINYCBOR_CAP_FLOAT64
#error "TinyCBOR: FLOAT64 is not supported by this target"
#endif
#if TINYCBOR_ENABLE_HEAP && !TINYCBOR_CAP_HEAP
#error "TinyCBOR: HEAP is not supported by this target"
#endif
#if TINYCBOR_ENABLE_PRETTY && !TINYCBOR_CAP_PRETTY
#error "TinyCBOR: PRETTY is not supported by this target"
#endif
#if TINYCBOR_ENABLE_STDIO && !TINYCBOR_CAP_STDIO
#error "TinyCBOR: STDIO is not supported by this target"
#endif
#if TINYCBOR_ENABLE_JSON && !TINYCBOR_CAP_JSON
#error "TinyCBOR: JSON is not supported by this target"
#endif

#if TINYCBOR_ENABLE_FLOAT16 && !TINYCBOR_ENABLE_FLOAT32
#error "TinyCBOR: FLOAT16 requires FLOAT32"
#endif
#if TINYCBOR_ENABLE_STDIO && !TINYCBOR_ENABLE_PRETTY
#error "TinyCBOR: STDIO requires PRETTY"
#endif
#if TINYCBOR_ENABLE_JSON && !(TINYCBOR_ENABLE_PRETTY && TINYCBOR_ENABLE_HEAP && TINYCBOR_ENABLE_STDIO)
#error "TinyCBOR: JSON requires PRETTY, HEAP and STDIO"
#endif

#ifndef TINYCBOR_MAX_RECURSIONS
#if defined(__AVR__)
#define TINYCBOR_MAX_RECURSIONS 8
#else
#define TINYCBOR_MAX_RECURSIONS 32
#endif
#endif
#if TINYCBOR_MAX_RECURSIONS < 1 || TINYCBOR_MAX_RECURSIONS > 1024
#error "TinyCBOR: TINYCBOR_MAX_RECURSIONS must be 1..1024"
#endif

#ifndef TINYCBOR_MAXDEPTH
#define TINYCBOR_MAXDEPTH 4
#endif
/* The wrappers own fixed arrays. Limit capacity conservatively on AVR. */
#if TINYCBOR_ENABLE_CPP_WRAPPERS
#if defined(__AVR__)
#define TINYCBOR_CONFIG_DEPTH_LIMIT 16
#else
#define TINYCBOR_CONFIG_DEPTH_LIMIT 1024
#endif
#if TINYCBOR_MAXDEPTH < 1 || TINYCBOR_MAXDEPTH > TINYCBOR_CONFIG_DEPTH_LIMIT
#error "TinyCBOR: TINYCBOR_MAXDEPTH is outside the supported range"
#endif
#define TINYCBOR_CONFIG_DEPTH TINYCBOR_MAXDEPTH
#else
#define TINYCBOR_CONFIG_DEPTH 0
#endif

/* The new interface is authoritative. Do not mix it with upstream knobs
 * which change public declarations, traversal or reader/writer semantics. */
#if defined(CBOR_NO_FLOATING_POINT) || defined(CBOR_NO_HALF_FLOAT_TYPE) || \
    defined(CBOR_NO_VALIDATION_API) || defined(CBOR_NO_PRETTY_API) || \
    defined(CBOR_NO_ENCODER_API) || defined(CBOR_NO_PARSER_API) || \
    defined(CBOR_PARSER_MAX_RECURSIONS) || defined(CBOR_ENCODER_WRITER_CONTROL) || \
    defined(CBOR_PARSER_READER_CONTROL) || defined(CBOR_ENCODER_WRITE_FUNCTION) || \
    defined(CBOR_PARSER_CAN_READ_BYTES_FUNCTION) || defined(CBOR_PARSER_READ_BYTES_FUNCTION) || \
    defined(CBOR_PARSER_ADVANCE_BYTES_FUNCTION) || defined(CBOR_PARSER_TRANSFER_STRING_FUNCTION) || \
    defined(CBOR_PARSER_NO_STRICT_CHECKS) || defined(CBOR_ENCODER_NO_CHECK_USER) || \
    defined(CBOR_CUSTOM_ALLOC_INCLUDE) || defined(WITHOUT_OPEN_MEMSTREAM) || \
    defined(HAVE_OPEN_FUNOPEN) || defined(HAVE_OPEN_FUNOPEN_SSIZE) || defined(HAVE_OPEN_FOPENCOOKIE)
#error "TinyCBOR: use TINYCBOR_ configuration instead of upstream switches"
#endif

#if !(TINYCBOR_ENABLE_FLOAT16 || TINYCBOR_ENABLE_FLOAT32 || TINYCBOR_ENABLE_FLOAT64)
#define CBOR_NO_FLOATING_POINT 1
#endif
#if !TINYCBOR_ENABLE_FLOAT16
#define CBOR_NO_HALF_FLOAT_TYPE 1
#endif
#if !TINYCBOR_ENABLE_VALIDATION
#define CBOR_NO_VALIDATION_API 1
#endif
#if !TINYCBOR_ENABLE_PRETTY
#define CBOR_NO_PRETTY_API 1
#endif
#if !TINYCBOR_ENABLE_EXTERNAL_IO
#define CBOR_ENCODER_WRITER_CONTROL -1
#define CBOR_PARSER_READER_CONTROL -1
#endif
#define CBOR_PARSER_MAX_RECURSIONS TINYCBOR_MAX_RECURSIONS

/* Arduino source-level names stay the same. Actual exported symbols encode
 * the effective features and resource limits: a consumer with different
 * settings fails to link, including with LTO and section GC. No runtime
 * checks, extra RAM or compiler-specific retention attributes are needed.
 */
#define TINYCBOR_CONFIG_SYMBOL_(name, a,b,c,d,e,f,g,h,i,j,r,w) name##_tc_##a##b##c##d##e##f##g##h##i##j##_r##r##_d##w
#define TINYCBOR_CONFIG_SYMBOL_I(name, a,b,c,d,e,f,g,h,i,j,r,w) TINYCBOR_CONFIG_SYMBOL_(name, a,b,c,d,e,f,g,h,i,j,r,w)
#define TINYCBOR_CONFIG_SYMBOL(name) TINYCBOR_CONFIG_SYMBOL_I(name, \
    TINYCBOR_ENABLE_FLOAT16, TINYCBOR_ENABLE_FLOAT32, TINYCBOR_ENABLE_FLOAT64, \
    TINYCBOR_ENABLE_VALIDATION, TINYCBOR_ENABLE_HEAP, TINYCBOR_ENABLE_EXTERNAL_IO, \
    TINYCBOR_ENABLE_PRETTY, TINYCBOR_ENABLE_STDIO, TINYCBOR_ENABLE_JSON, \
    TINYCBOR_ENABLE_CPP_WRAPPERS, TINYCBOR_MAX_RECURSIONS, TINYCBOR_CONFIG_DEPTH)

#endif /* TINYCBOR_CONFIG_H */
