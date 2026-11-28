#pragma once
#include <cstdint>

using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0;
constexpr esp_err_t ESP_FAIL = -1;
constexpr esp_err_t ESP_ERR_TIMEOUT = 0x107;
constexpr int CONFIG_ML_MAX_PEERS = 16;

enum microlink_state_t { ML_STATE_IDLE = 0, ML_STATE_CONNECTED = 1, ML_STATE_ERROR = 2 };

struct microlink_config_t {
  const char* auth_key;
  const char* device_name;
  bool enable_derp;
  bool enable_stun;
  bool enable_disco;
  int max_peers;
  int wifi_tx_power_dbm;
  uint32_t priority_peer_ip;
  uint32_t disco_heartbeat_ms;
  uint32_t stun_interval_ms;
  uint32_t ctrl_watchdog_ms;
};

struct microlink_s {
  int id;
};

microlink_s* microlink_init(const microlink_config_t* config);
esp_err_t microlink_start(microlink_s* ml);
esp_err_t microlink_stop(microlink_s* ml);
void microlink_destroy(microlink_s* ml);
bool microlink_is_connected(const microlink_s* ml);
microlink_state_t microlink_get_state(const microlink_s* ml);
uint32_t microlink_resolve(const microlink_s* ml, const char* host);
void microlink_ip_to_str(uint32_t ip, char* buf);
esp_err_t microlink_prepare_peer(microlink_s* ml, uint32_t peerIp, uint32_t timeoutMs);
const char* microlink_default_device_name();
