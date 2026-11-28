#include <Arduino.h>
#include <NetworkClient.h>
#include <TailscaleManager.h>
#include <TailscaleNetworkClient.h>
#include <WireGuardClock.h>
#include <gtest/gtest.h>
#include <microlink.h>

#include <cstdio>

namespace {
struct MockMicroLinkState {
  microlink_s instance{1};
  int initCalls = 0;
  int startCalls = 0;
  int stopCalls = 0;
  int destroyCalls = 0;
  bool connected = false;
  esp_err_t stopResult = ESP_OK;
  esp_err_t preparePeerResult = ESP_OK;
  uint32_t resolvedIp = 0x64400001U;  // 100.64.0.1
};

MockMicroLinkState mockMl;
}  // namespace

bool prepareWireGuardClock() { return true; }

microlink_s* microlink_init(const microlink_config_t*) {
  ++mockMl.initCalls;
  return &mockMl.instance;
}
esp_err_t microlink_start(microlink_s*) {
  ++mockMl.startCalls;
  return ESP_OK;
}
esp_err_t microlink_stop(microlink_s*) {
  ++mockMl.stopCalls;
  return mockMl.stopResult;
}
void microlink_destroy(microlink_s*) { ++mockMl.destroyCalls; }
bool microlink_is_connected(const microlink_s*) { return mockMl.connected; }
microlink_state_t microlink_get_state(const microlink_s*) {
  return mockMl.connected ? ML_STATE_CONNECTED : ML_STATE_IDLE;
}
uint32_t microlink_resolve(const microlink_s*, const char*) { return mockMl.resolvedIp; }
void microlink_ip_to_str(uint32_t ip, char* buf) {
  std::snprintf(buf, 16, "%u.%u.%u.%u", (ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
}
esp_err_t microlink_prepare_peer(microlink_s*, uint32_t, uint32_t) { return mockMl.preparePeerResult; }
const char* microlink_default_device_name() { return "crosspoint-x4pro"; }

TEST(TailscaleManagerTest, CleanTimeoutStopsAndDestroysBeforeNextAttemptAndTracksMagicDnsFailure) {
  mockMl = {};
  mockMl.connected = false;
  mockMl.stopResult = ESP_OK;
  NetworkClient::connectResult = 1;

  TailscaleNetworkClient client;
  EXPECT_EQ(client.connect("olympus.tail.ts.net", 3000, 15000), 0);
  EXPECT_TRUE(client.lastConnectTailnetFailed());
  EXPECT_EQ(mockMl.initCalls, 1);
  EXPECT_EQ(mockMl.stopCalls, 1);
  EXPECT_EQ(mockMl.destroyCalls, 1);

  // Subsequent successful tailnet connect clears lastConnectTailnetFailed even if TCP fails.
  mockMl.connected = true;
  NetworkClient::connectResult = 0;
  EXPECT_EQ(client.connect("olympus.tail.ts.net", 3000, 15000), 0);
  EXPECT_FALSE(client.lastConnectTailnetFailed());
  EXPECT_EQ(mockMl.initCalls, 2);

  TAILSCALE.shutdown();
  EXPECT_EQ(mockMl.stopCalls, 2);
  EXPECT_EQ(mockMl.destroyCalls, 2);
}

// Intentionally latches the TAILSCALE singleton until process exit; runs in its
// own process via gtest_discover_tests.
TEST(TailscaleManagerTest, TeardownTimeoutSkipsDestroyAndBlocksRestartUntilReboot) {
  mockMl = {};
  mockMl.connected = false;
  mockMl.stopResult = ESP_ERR_TIMEOUT;

  uint32_t peerIp = 0;
  EXPECT_FALSE(TAILSCALE.prepareHost("olympus.tail.ts.net", 3000, peerIp));
  EXPECT_EQ(mockMl.initCalls, 1);
  EXPECT_EQ(mockMl.stopCalls, 1);
  EXPECT_EQ(mockMl.destroyCalls, 0);

  // Even if Tailscale would now succeed, do not start a second concurrent instance.
  mockMl.connected = true;
  mockMl.stopResult = ESP_OK;
  EXPECT_FALSE(TAILSCALE.prepareHost("olympus.tail.ts.net", 3000, peerIp));
  EXPECT_EQ(mockMl.initCalls, 1);
  EXPECT_EQ(mockMl.destroyCalls, 0);
}
