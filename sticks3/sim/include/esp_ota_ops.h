#pragma once
// The stick's two app slots and the bootloader's trial of a new version (ESP-IDF's esp_ota_ops.h), on the simulator:
// pretend images in SIM_SAVE (sim/src/ota.cpp).
#include <cstdint>

#include "esp_sleep.h"

typedef int esp_err_t;
#define ESP_FAIL -1
#define ESP_ERR_INVALID_ARG 0x102

enum esp_ota_img_states_t {
  ESP_OTA_IMG_NEW = 0,
  ESP_OTA_IMG_PENDING_VERIFY = 1,
  ESP_OTA_IMG_VALID = 2,
  ESP_OTA_IMG_INVALID = 3,
  ESP_OTA_IMG_ABORTED = 4,
  ESP_OTA_IMG_UNDEFINED = -1,
};
struct esp_partition_t {
  int slot;
};

const esp_partition_t *esp_ota_get_running_partition();  // nullptr while the simulator's own build runs
const esp_partition_t *esp_ota_get_last_invalid_partition();
esp_err_t esp_ota_get_state_partition(const esp_partition_t *partition, esp_ota_img_states_t *state);
esp_err_t esp_partition_get_sha256(const esp_partition_t *partition, uint8_t *sha);
esp_err_t esp_ota_mark_app_valid_cancel_rollback();
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot();
