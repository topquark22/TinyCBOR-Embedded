#include <Arduino.h>
#include <tinycbor.h>

#include <assert.h>
#include <string.h>
#include "configuration/correctness_checks.h"

#if !TINYCBOR_ENABLE_CPP_WRAPPERS
#error Test requires C++ wrappers
#endif

class BufferPrint : public Print {
public:
  char text[64] = {};
  size_t length = 0;
  size_t write(const uint8_t* buffer, size_t size) {
    if (size >= sizeof(text) - length) return 0;
    memcpy(text + length, buffer, size);
    length += size;
    return size;
  }
};

int main() {
  assert(checkCoreBoundaries());
  assert(checkWrapperBoundaries());
  TinyCBOR.init();
  uint8_t buffer[64];
  TinyCBOR.Encoder.init(buffer, sizeof(buffer));
  assert(TinyCBOR.Encoder.create_array(1) == CborNoError);
  for (unsigned i = 1; i < TINYCBOR_MAXDEPTH - 1; ++i)
    assert(TinyCBOR.Encoder.create_array(1) == CborNoError);
  assert(TinyCBOR.Encoder.create_array(1) == CborErrorNestingTooDeep);
  assert(TinyCBOR.Encoder.encode_uint(42) == CborNoError);
  for (unsigned i = 1; i < TINYCBOR_MAXDEPTH; ++i)
    assert(TinyCBOR.Encoder.close_container() == CborNoError);

  assert(TinyCBOR.Parser.init(buffer, TinyCBOR.Encoder.get_buffer_size(), 0) == CborNoError);
  for (unsigned i = 1; i < TINYCBOR_MAXDEPTH; ++i)
    assert(TinyCBOR.Parser.enter_container() == CborNoError);
  assert(TinyCBOR.Parser.enter_container() == CborErrorNestingTooDeep);
  assert(TinyCBOR.Parser.get_depth() == TINYCBOR_MAXDEPTH - 1);
  assert(TinyCBOR.Parser.leave_container() == CborErrorIllegalType);
  assert(TinyCBOR.Parser.get_uint64() == 42 && TinyCBOR.Parser.get_error() == CborNoError);
  for (unsigned i = 1; i < TINYCBOR_MAXDEPTH; ++i)
    assert(TinyCBOR.Parser.leave_container() == CborNoError);
  assert(TinyCBOR.Parser.at_end_of_data());

  const uint8_t map[] = {0xa1, 0x01, 0x02};
  assert(TinyCBOR.Parser.init(map, sizeof(map), 0) == CborNoError);
  assert(TinyCBOR.Parser.enter_container() == CborNoError && TinyCBOR.Parser.is_key());
  assert(TinyCBOR.Parser.advance_fixed() == CborNoError && !TinyCBOR.Parser.is_key());
  assert(TinyCBOR.Parser.get_uint64() == 2 && TinyCBOR.Parser.leave_container() == CborNoError);

#if TINYCBOR_ENABLE_PRETTY
  BufferPrint pretty;
  const uint8_t text[] = {0x62, 'o', 'k'};
  assert(TinyCBOR.Parser.init(text, sizeof(text), 0) == CborNoError);
  assert(TinyCBOR.Parser.pretty_print(pretty) == CborNoError);
  assert(strcmp(pretty.text, "\"ok\"") == 0);
#endif
#if TINYCBOR_ENABLE_JSON
  BufferPrint json;
  assert(TinyCBOR.Parser.init(text, sizeof(text), 0) == CborNoError);
  assert(TinyCBOR.Parser.to_json(json) == CborNoError);
  assert(strcmp(json.text, "\"ok\"") == 0);
#endif
}
