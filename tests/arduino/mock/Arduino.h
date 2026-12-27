#ifndef TINYCBOR_TEST_ARDUINO_H
#define TINYCBOR_TEST_ARDUINO_H

#include <stddef.h>
#include <stdint.h>

class Print {
public:
  virtual size_t write(const uint8_t *buffer, size_t length) = 0;
};

#endif
