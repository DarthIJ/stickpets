// The stick's debug pages (http://sticks3.local/...) on the simulator, at http://localhost:SIM_PORT/...: the game's own
// handlers, answered one request at a time from its loop, as the stick's WebServer does.
#include <WebServer.h>
#include <WiFi.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <sstream>

namespace {
int port() {
  const char *p = getenv("SIM_PORT");
  return p ? atoi(p) : 0;
}

String decode(const std::string &s) {
  std::string out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '+') out += ' ';
    else if (s[i] == '%' && i + 2 < s.size() && isxdigit(s[i + 1]) && isxdigit(s[i + 2]))
      out += (char)std::stoi(s.substr(i + 1, 2), nullptr, 16), i += 2;
    else out += s[i];
  }
  return out;
}
}  // namespace

String IPAddress::toString() const { return port() ? "localhost:" + String(port()) : String("simulator"); }

void WebServer::begin() {
  if (!port() || listener >= 0) return;
  listener = socket(AF_INET, SOCK_STREAM, 0);
  int yes = 1;
  setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  sockaddr_in at = {};
  at.sin_family = AF_INET, at.sin_port = htons(port()), at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(listener, (sockaddr *)&at, sizeof at) || listen(listener, 8)) {
    printf("sim: can't serve on port %d: %s\n", port(), strerror(errno));
    close(listener), listener = -1;
    return;
  }
  fcntl(listener, F_SETFL, O_NONBLOCK);
  fcntl(listener, F_SETFD, FD_CLOEXEC);  // a nap starts the program again: let the port go with it
}

void WebServer::stop() {
  if (listener >= 0) close(listener), listener = -1;
}

void WebServer::handleClient() {
  if (listener < 0) return;
  client = accept(listener, nullptr, nullptr);
  if (client < 0) return;
  // macOS hands the listener's O_NONBLOCK on to the connection: block instead, for at most 2 s each way.
  fcntl(client, F_SETFL, fcntl(client, F_GETFL) & ~O_NONBLOCK);
  fcntl(client, F_SETFD, FD_CLOEXEC);
  timeval wait = {2, 0};
  int yes = 1;
  setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
  setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &wait, sizeof wait);
#ifdef SO_NOSIGPIPE
  setsockopt(client, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);  // a client that hangs up mustn't end the game
#endif
  std::string request;
  char buffer[1024];
  while (request.find("\r\n\r\n") == std::string::npos) {
    ssize_t n = read(client, buffer, sizeof buffer);
    if (n <= 0) break;
    request.append(buffer, n);
  }
  // "GET /press?key=a HTTP/1.1"
  size_t from = request.find(' '), to = request.find(' ', from + 1);
  if (from != std::string::npos && to != std::string::npos && !route(request.substr(from + 1, to - from - 1)))
    send(404, "text/plain", "not found\n");
  if (client >= 0) close(client), client = -1;
}

bool WebServer::route(const std::string &request) {
  size_t q = request.find('?');
  std::string path = request.substr(0, q), query = q == std::string::npos ? "" : request.substr(q + 1);
  args.clear();
  std::istringstream pairs(query);
  for (std::string pair; std::getline(pairs, pair, '&');) {
    size_t eq = pair.find('=');
    args[decode(pair.substr(0, eq))] = eq == std::string::npos ? String() : decode(pair.substr(eq + 1));
  }
  auto handler = handlers.find(path);
  if (handler == handlers.end()) return false;
  contentLength = -1;
  handler->second();
  return true;
}

void WebServer::write(const char *data, size_t length) {
  if (capture) capture->append(data, length);
  else
    while (client >= 0 && length) {
#ifndef MSG_NOSIGNAL  // macOS: SO_NOSIGPIPE above
#define MSG_NOSIGNAL 0
#endif
      ssize_t n = ::send(client, data, length, MSG_NOSIGNAL);
      if (n <= 0) return void(close(client)), void(client = -1);  // gone, or stuck for 2 s
      data += n, length -= n;
    }
}

void WebServer::send(int code, const char *type, const String &body) {
  if (!capture) {
    char head[256];
    int n = snprintf(head, sizeof head, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\nConnection: close\r\nAccess-Control-Allow-Origin: *\r\n\r\n",
                     code, code == 200 ? "OK" : "Error", type, contentLength >= 0 ? contentLength : (long)body.size());
    write(head, n);
  }
  write(body.data(), body.size());
}

void WebServer::sendContent(const char *data, size_t length) { write(data, length); }

std::string WebServer::call(const std::string &request) {
  std::string body;
  capture = &body;
  if (!route(request)) body = "not found\n";
  capture = nullptr;
  return body;
}
