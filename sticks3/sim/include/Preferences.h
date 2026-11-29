#pragma once
// The stick's flash storage (NVS): one file per key in the folder SIM_SAVE.
#include <Arduino.h>
#include <sys/stat.h>

class Preferences {
  std::string space;
  std::string path(const char *key) const {
    const char *dir = getenv("SIM_SAVE");
    return std::string(dir && *dir ? dir : "save") + "/" + space + "." + key;
  }

 public:
  bool begin(const char *name, bool) { return space = name, true; }
  void end() {}
  size_t putBytes(const char *key, const void *data, size_t length) {
    FILE *f = fopen(path(key).c_str(), "wb");
    if (!f) return 0;
    size_t n = fwrite(data, 1, length, f);
    fclose(f);
    return n;
  }
  size_t getBytesLength(const char *key) {
    struct stat s;
    return stat(path(key).c_str(), &s) ? 0 : s.st_size;
  }
  size_t getBytes(const char *key, void *data, size_t length) {
    FILE *f = fopen(path(key).c_str(), "rb");
    if (!f) return 0;
    size_t n = fread(data, 1, length, f);
    fclose(f);
    return n;
  }
  bool remove(const char *key) { return std::remove(path(key).c_str()) == 0; }
  size_t putString(const char *key, const String &value) { return putBytes(key, value.data(), value.size()); }
  String getString(const char *key) {
    std::string s(getBytesLength(key), 0);
    getBytes(key, s.data(), s.size());
    return String(s);
  }
};
