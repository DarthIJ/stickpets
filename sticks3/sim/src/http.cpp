// Arduino's HTTP client on the simulator (HTTPClient.h): plain HTTP/1.1 over POSIX sockets, for the stick link.
#include <HTTPClient.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>

#ifndef MSG_NOSIGNAL  // macOS: SO_NOSIGPIPE below
#define MSG_NOSIGNAL 0
#endif

namespace {
// As the stick's HTTPClient answers when there is no answer.
const int REFUSED = -1, SEND_FAILED = -3, READ_TIMEOUT = -11;

bool connectWithin(int fd, const sockaddr *to, socklen_t length, int ms) {
  int flags = fcntl(fd, F_GETFL);
  fcntl(fd, F_SETFL, flags | O_NONBLOCK);
  int failed = connect(fd, to, length);
  if (failed && errno == EINPROGRESS) {
    pollfd ready = {fd, POLLOUT, 0};
    int error = 0;
    socklen_t size = sizeof error;
    failed = poll(&ready, 1, ms) != 1 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) || error;
  }
  fcntl(fd, F_SETFL, flags);
  return !failed;
}

bool sendAll(int fd, const uint8_t *data, size_t length) {
  while (length) {
    ssize_t n = send(fd, data, length, MSG_NOSIGNAL);
    if (n <= 0) return false;  // gone, or stuck past the timeout
    data += n, length -= n;
  }
  return true;
}
}  // namespace

int NetworkClient::available() {
  pollfd ready = {fd, POLLIN, 0};
  if (buffered.empty() && fd >= 0 && poll(&ready, 1, 0) == 1) {
    char chunk[4096];
    ssize_t n = recv(fd, chunk, sizeof chunk, 0);
    if (n > 0) buffered.append(chunk, n);
    else ::close(fd), fd = -1;  // the other end is done, or gone
  }
  return buffered.size();
}

int NetworkClient::read(uint8_t *data, size_t size) {
  size_t n = std::min(size, buffered.size());
  memcpy(data, buffered.data(), n);
  buffered.erase(0, n);
  return n;
}

void NetworkClient::close() {
  if (fd >= 0) ::close(fd), fd = -1;
  buffered.clear();
}

bool HTTPClient::begin(const String &url) {
  if (url.compare(0, 7, "http://")) return false;
  size_t slash = url.find('/', 7), colon = url.find(':', 7);
  path = slash == std::string::npos ? "/" : url.substr(slash);
  host = url.substr(7, std::min(slash, colon) - 7);
  port = colon < slash ? url.substr(colon + 1, slash - colon - 1) : "80";
  headers.clear();
  return !host.empty();
}

int HTTPClient::request(const char *method, const uint8_t *payload, size_t length) {
  end();
  size = -1;
  addrinfo hints = {}, *found = nullptr;
  hints.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(host.c_str(), port.c_str(), &hints, &found)) return REFUSED;
  int fd = -1;
  for (addrinfo *at = found; at && fd < 0; at = at->ai_next) {
    fd = socket(at->ai_family, at->ai_socktype, at->ai_protocol);
    if (fd >= 0 && !connectWithin(fd, at->ai_addr, at->ai_addrlen, connectMs)) ::close(fd), fd = -1;
  }
  freeaddrinfo(found);
  if (fd < 0) return REFUSED;
  body.fd = fd;
  fcntl(fd, F_SETFD, FD_CLOEXEC);  // a restart starts the program again: let the connection go with it
  timeval wait = {timeoutMs / 1000, timeoutMs % 1000 * 1000};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &wait, sizeof wait);
#ifdef SO_NOSIGPIPE
  int yes = 1;
  setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
#endif
  std::string head = std::string(method) + " " + path + " HTTP/1.1\r\nHost: " + host + ":" + port +
                     "\r\nConnection: close\r\n" + headers;
  if (strcmp(method, "GET")) head += "Content-Length: " + std::to_string(length) + "\r\n";
  head += "\r\n";
  if (!sendAll(fd, (const uint8_t *)head.data(), head.size()) || !sendAll(fd, payload, length)) return end(), SEND_FAILED;

  // The status line and the headers; what comes after them is the start of the body.
  std::string &got = body.buffered;
  size_t ends;
  while ((ends = got.find("\r\n\r\n")) == std::string::npos) {
    char chunk[4096];
    ssize_t n = recv(fd, chunk, sizeof chunk, 0);
    if (n <= 0) return end(), READ_TIMEOUT;
    got.append(chunk, n);
  }
  std::string answer = got.substr(0, ends);
  got.erase(0, ends + 4);
  for (char &ch : answer) ch = tolower(ch);
  size_t sized = answer.find("\r\ncontent-length:");
  if (sized != std::string::npos) size = atoi(answer.c_str() + sized + 17);
  size_t space = answer.find(' ');
  return answer.compare(0, 5, "http/") || space == std::string::npos ? READ_TIMEOUT : atoi(answer.c_str() + space);
}

// A close right after the headers reaches a computer's socket a moment later: wait that moment (only while nothing has
// come yet), so a dropped download looks the same on every run.
NetworkClient *HTTPClient::getStreamPtr() {
  pollfd ready = {body.fd, POLLIN, 0};
  if (body.buffered.empty() && body.fd >= 0 && poll(&ready, 1, 100) == 1) body.available();
  return body.connected() ? &body : nullptr;
}
