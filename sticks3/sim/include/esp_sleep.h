#pragma once
// ESP-IDF's deep sleep, on the simulator: sleep blanks the window until a wake source fires, then starts the program
// again (sim.cpp).
#include <cstdint>

#include "sim.h"

#ifndef ESP_OK
#define ESP_OK 0
#endif
enum esp_sleep_source_t { ESP_SLEEP_WAKEUP_UNDEFINED = 0, ESP_SLEEP_WAKEUP_EXT1 = 3, ESP_SLEEP_WAKEUP_TIMER = 4 };
enum esp_sleep_ext1_wakeup_mode_t { ESP_EXT1_WAKEUP_ANY_LOW = 0 };
enum esp_sleep_pd_domain_t { ESP_PD_DOMAIN_RTC_PERIPH };
enum esp_sleep_pd_option_t { ESP_PD_OPTION_ON };

inline uint64_t simExt1Mask = 0, simTimerUs = 0;
inline esp_sleep_source_t esp_sleep_get_wakeup_cause() { return (esp_sleep_source_t)sim::wakeCause(); }
inline uint64_t esp_sleep_get_ext1_wakeup_status() { return sim::wakePins(); }
inline int esp_sleep_enable_ext1_wakeup_io(uint64_t mask, esp_sleep_ext1_wakeup_mode_t) { return simExt1Mask = mask, 0; }
inline int esp_sleep_enable_timer_wakeup(uint64_t us) { return simTimerUs = us, 0; }
inline int esp_sleep_pd_config(esp_sleep_pd_domain_t, esp_sleep_pd_option_t) { return 0; }
[[noreturn]] inline void esp_deep_sleep_start() { sim::deepSleep(simExt1Mask, simTimerUs); }
