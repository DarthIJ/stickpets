#pragma once

#include <stddef.h>
#include <stdint.h>

struct Pet;
namespace m5gfx { class M5Canvas; }

struct FeatureRecord {
  uint16_t version;
  void *data;  // a plain record in the pet, starting with a uint16_t version
  size_t size;
};

struct Feature {
  const char *key;  // unique base name, at most 13 characters (.a and .b are appended)
  FeatureRecord (*record)(Pet &);
  void (*minute)(Pet &) = nullptr;  // after need caps, before health and care
  bool (*news)(Pet &) = nullptr;    // consume at most one event; true means the caller saves
  void (*drawRoom)(m5gfx::M5Canvas &, const Pet &) = nullptr;
};
