#include <esp_heap_caps.h>
#include <sdkconfig.h>
#include <stddef.h>

void* __real_esp_mbedtls_mem_calloc(size_t count, size_t size);

void* __wrap_esp_mbedtls_mem_calloc(size_t count, size_t size) {
  // Mbed TLS allocates each full-size TLS record buffer as a single object.
  // The SDK's existing heap_caps_free also accepts PSRAM pointers.
  if (count == 1 && size >= CONFIG_MBEDTLS_SSL_MAX_CONTENT_LEN) {
    void* buffer = heap_caps_calloc(count, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (buffer != NULL) {
      return buffer;
    }
  }
  return __real_esp_mbedtls_mem_calloc(count, size);
}
