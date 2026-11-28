#pragma once
#include <cstddef>

struct HalFile {
  size_t fileSize() const { return 0; }
  int read(void*, size_t) { return 0; }
};

struct StorageStub {
  bool exists(const char*) const { return false; }
  bool openFileForRead(const char*, const char*, HalFile&) { return false; }
  bool openFileForWrite(const char*, const char*, HalFile&) { return false; }
  bool remove(const char*) { return false; }
};

inline StorageStub Storage;
