#ifndef TINYCBOR_ARDUINO_CONFIG_H
#define TINYCBOR_ARDUINO_CONFIG_H

/* Interim Arduino packaging: the buffer-based C core only.
 * The public profiles and feature overrides will be implemented separately.
 * Every Arduino translation unit that needs these settings includes this file.
 */
#define TINYCBOR_ARDUINO_CORE_ONLY 1

#ifndef CBOR_NO_FLOATING_POINT
#define CBOR_NO_FLOATING_POINT 1
#endif
#ifndef CBOR_NO_PRETTY_API
#define CBOR_NO_PRETTY_API 1
#endif
#ifndef CBOR_NO_VALIDATION_API
#define CBOR_NO_VALIDATION_API 1
#endif

#ifndef CBOR_PARSER_MAX_RECURSIONS
#if defined(__AVR__)
#define CBOR_PARSER_MAX_RECURSIONS 8
#else
#define CBOR_PARSER_MAX_RECURSIONS 32
#endif
#endif

#endif /* TINYCBOR_ARDUINO_CONFIG_H */
