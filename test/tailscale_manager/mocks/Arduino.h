#pragma once
#include <cstdint>

inline unsigned long mockMillisValue = 0;
inline unsigned long millis() { return mockMillisValue; }
inline void delay(unsigned long ms) { mockMillisValue += ms; }
