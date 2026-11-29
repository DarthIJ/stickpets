#pragma once
// The ESP32's RTC pins, which power.h hands the wake buttons to for sleep: nothing to do on the simulator.
enum gpio_num_t { GPIO_NUM_11 = 11, GPIO_NUM_12 = 12, GPIO_NUM_13 = 13 };
inline int rtc_gpio_deinit(gpio_num_t) { return 0; }
inline int rtc_gpio_pullup_en(gpio_num_t) { return 0; }
inline int rtc_gpio_pulldown_dis(gpio_num_t) { return 0; }
