#pragma once
// A FreeRTOS task on the simulator: a thread of its own (the stick link's, src/link.cpp).
#include <cstdint>
#include <thread>

inline int xTaskCreatePinnedToCore(void (*task)(void *), const char *, uint32_t, void *arg, int, void **, int) {
  std::thread(task, arg).detach();
  return 1;
}
