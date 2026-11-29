#pragma once
// Arduino's HTTP client on the simulator, as much of it as the stick link uses (src/link.cpp): plain HTTP over the
// computer's sockets, one request per connection (sim/src/http.cpp).
#include <Arduino.h>

// The body of a response, as it arrives.
class NetworkClient {
 public:
  int available();
  int read(uint8_t *data, size_t size);
  bool connected() { return !buffered.empty() || fd >= 0; }

 private:
  friend class HTTPClient;
  int fd = -1;
  std::string buffered;
  void close();
};

class HTTPClient {
 public:
  ~HTTPClient() { end(); }
  bool begin(const String &url);  // http://host[:port][/path]
  void end() { body.close(); }
  void setReuse(bool) {}  // one request per connection, always
  void setConnectTimeout(int32_t ms) { connectMs = ms; }
  void setTimeout(uint16_t ms) { timeoutMs = ms; }
  void addHeader(const String &name, const String &value) { headers += name + ": " + value + "\r\n"; }
  int GET() { return request("GET", nullptr, 0); }
  int POST(const String &payload) { return request("POST", (const uint8_t *)payload.data(), payload.size()); }
  int PUT(uint8_t *payload, size_t size) { return request("PUT", payload, size); }
  int getSize() { return size; }  // Content-Length, or -1
  NetworkClient *getStreamPtr();  // nullptr once the connection is gone with nothing left to read, as the stick's

 private:
  std::string host, port, path, headers;
  int32_t connectMs = 5000;
  uint16_t timeoutMs = 5000;
  int size = -1;
  NetworkClient body;
  int request(const char *method, const uint8_t *payload, size_t length);
};
