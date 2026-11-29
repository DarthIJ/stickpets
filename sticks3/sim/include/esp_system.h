#pragma once
// ESP-IDF's reset reason, on the simulator: how this start came about (sim.cpp), or a crash when the pretend image on
// trial crashed (SIM_REJECT_UPDATES=1, sim/src/ota.cpp).
#include "sim.h"

enum esp_reset_reason_t {
  ESP_RST_UNKNOWN,
  ESP_RST_POWERON,
  ESP_RST_EXT,
  ESP_RST_SW,
  ESP_RST_PANIC,
  ESP_RST_INT_WDT,
  ESP_RST_TASK_WDT,
  ESP_RST_WDT,
  ESP_RST_DEEPSLEEP,
  ESP_RST_BROWNOUT,
  ESP_RST_SDIO,
  ESP_RST_USB,
};
inline esp_reset_reason_t esp_reset_reason() { return (esp_reset_reason_t)sim::resetReason(); }
