#pragma once
// The stick's debug web server on the simulator: the game's own handlers, served at http://localhost:SIM_PORT
// (sim/src/web.cpp). Requests are answered inside the game's loop, as on the stick. Scripts call them too.
#include <Arduino.h>

#include <functional>
#include <map>

class WebServer {
 public:
  explicit WebServer(int) {}
  void on(const char *path, std::function<void()> handler) { handlers[path] = handler; }
  void begin();
  void stop();
  void handleClient();
  bool hasArg(const char *name) { return args.count(name); }
  String arg(const char *name) { return hasArg(name) ? args[name] : String(); }
  void setContentLength(size_t length) { contentLength = length; }
  void send(int code, const char *type, const String &body);
  void sendContent(const char *data, size_t length);
  // Runs the handler for "path?query" without a connection and returns what it sent, or "" when there is none.
  std::string call(const std::string &request);

 private:
  std::map<std::string, std::function<void()>> handlers;
  std::map<std::string, String> args;
  long contentLength = -1;
  int listener = -1, client = -1;
  std::string *capture = nullptr;
  bool route(const std::string &request);
  void write(const char *data, size_t length);
};
