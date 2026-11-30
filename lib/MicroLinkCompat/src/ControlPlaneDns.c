#include <esp_attr.h>
#include <esp_log.h>
#include <lwip/ip4_addr.h>
#include <lwip/netdb.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

static const char CONTROL_HOST[] = "controlplane.tailscale.com";
static const uint32_t CACHE_MARKER = 0x4350444E;
static const time_t MAX_CACHE_AGE = 24 * 60 * 60;

// Wi-Fi sync can restart the reader, so retain the address in RTC memory.
static RTC_NOINIT_ATTR struct {
  uint32_t marker;
  ip4_addr_t address;
  time_t resolvedAt;
} controlAddress;

int __real_lwip_getaddrinfo(const char* host, const char* port, const struct addrinfo* hints, struct addrinfo** result);

int __wrap_lwip_getaddrinfo(const char* host, const char* port, const struct addrinfo* hints,
                            struct addrinfo** result) {
  const int status = __real_lwip_getaddrinfo(host, port, hints, result);
  if (host == NULL || strcmp(host, CONTROL_HOST) != 0 || result == NULL || hints == NULL ||
      hints->ai_socktype != SOCK_STREAM || (hints->ai_family != AF_UNSPEC && hints->ai_family != AF_INET) ||
      (hints->ai_flags & AI_NUMERICHOST) != 0) {
    return status;
  }

  const time_t now = time(NULL);
  if (status == 0) {
    const struct addrinfo* answer = *result;
    if (now > 0 && answer != NULL && answer->ai_family == AF_INET && answer->ai_addr != NULL &&
        answer->ai_addrlen >= sizeof(struct sockaddr_in)) {
      const struct sockaddr_in* ipv4 = (const struct sockaddr_in*)answer->ai_addr;
      controlAddress.address.addr = ipv4->sin_addr.s_addr;
      controlAddress.resolvedAt = now;
      controlAddress.marker = CACHE_MARKER;
    }
    return status;
  }

  if (status != EAI_FAIL || controlAddress.marker != CACHE_MARKER || controlAddress.address.addr == 0 ||
      controlAddress.resolvedAt <= 0 || now < controlAddress.resolvedAt ||
      now - controlAddress.resolvedAt > MAX_CACHE_AGE) {
    return status;
  }

  char address[IP4ADDR_STRLEN_MAX];
  if (ip4addr_ntoa_r(&controlAddress.address, address, sizeof(address)) == NULL) {
    return status;
  }
  // Substitute only the dial address. MicroLink still uses the original host and Noise key.
  struct addrinfo numericHints = *hints;
  numericHints.ai_flags |= AI_NUMERICHOST;
  ESP_LOGE("TAIL", "Control DNS failed, trying the last resolved address");
  return __real_lwip_getaddrinfo(address, port, &numericHints, result);
}
