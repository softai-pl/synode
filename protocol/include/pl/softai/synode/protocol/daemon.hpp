#pragma once

#include <atomic>
#include <string>
#include <thread>

namespace pl::softai::synode::protocol {

// Loopback UDP echo for one workspace. This is not a QUIC library and not core.softai.internal.
class UdpDaemon {
 public:
  explicit UdpDaemon(const std::string& listen);
  ~UdpDaemon();

  UdpDaemon(const UdpDaemon&) = delete;
  UdpDaemon& operator=(const UdpDaemon&) = delete;

  int port() const { return port_; }
  const std::string& listen() const { return listen_; }
  void serve();
  void stop();

 private:
  void close_fd();

  std::string listen_;
  int fd_{-1};
  int port_{0};
  std::atomic<bool> running_{false};
};

}  // namespace pl::softai::synode::protocol
