#pragma once
// The internet clock on the simulator: once connected, it sets the stick's clock to the simulator's time of day.
#include <Arduino.h>

inline void (*simSyncCallback)(timeval *) = nullptr;
inline void sntp_set_time_sync_notification_cb(void (*callback)(timeval *)) { simSyncCallback = callback; }
inline void configTzTime(const char *tz, const char *, const char *) {
  setenv("TZ", tz, 1), tzset();
  sim::clockSyncing(simSyncCallback);
}
inline void esp_sntp_stop() { sim::clockSyncing(nullptr); }
