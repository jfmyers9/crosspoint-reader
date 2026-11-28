#pragma once
#include <cstdint>

struct IPAddress {
  uint8_t octets[4];
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : octets{a, b, c, d} {}
};

class NetworkClient {
 public:
  virtual ~NetworkClient() = default;
  virtual int connect(const char*, uint16_t) { return connectResult; }
  virtual int connect(const char*, uint16_t, int32_t) { return connectResult; }
  virtual int connect(IPAddress, uint16_t, int32_t) { return connectResult; }
  inline static int connectResult = 1;
};
