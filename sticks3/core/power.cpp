#include "power.h"

// What a nap keeps in RTC memory (see power.h).
namespace power {
RTC_DATA_ATTR char naps[96] = "";
RTC_DATA_ATTR time_t sleptAt = 0;
RTC_DATA_ATTR uint8_t pm1IdleSleep = 255;
RTC_DATA_ATTR int sleptImuCtrl = -1, sleptImuConf = -1, sleptPm1Out = -1;
RTC_DATA_ATTR uint32_t sleptWakeMask = 0;
}  // namespace power
