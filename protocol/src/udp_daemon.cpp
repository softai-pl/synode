#include "pl/softai/synode/protocol/daemon.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <stdexcept>

namespace pl::softai::synode::protocol {
namespace {

struct HostPort {
  std::string host;
  int port;
};

HostPort parse_listen(const std::string& listen) {
  const auto split = listen.rfind(':');
  if (split == std::string::npos || split == 0 || split + 1 == listen.size()) {
    throw std::runtime_error("listen must be host:port");
  }
  HostPort address{listen.substr(0, split), std::stoi(listen.substr(split + 1))};
  if (address.host != "127.0.0.1" && address.host != "localhost") {
    throw std::runtime_error("daemon listens on loopback only");
  }
  return address;
}

}  // namespace

UdpDaemon::UdpDaemon(const std::string& listen) : listen_(listen) {
  const HostPort address = parse_listen(listen);
  fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd_ < 0) {
    throw std::runtime_error("daemon udp socket failed");
  }
  sockaddr_in bind_addr{};
  bind_addr.sin_family = AF_INET;
  bind_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  bind_addr.sin_port = htons(static_cast<std::uint16_t>(address.port));
  if (::bind(fd_, reinterpret_cast<sockaddr*>(&bind_addr), sizeof(bind_addr)) != 0) {
    close_fd();
    throw std::runtime_error("daemon udp bind failed");
  }
  socklen_t length = sizeof(bind_addr);
  if (::getsockname(fd_, reinterpret_cast<sockaddr*>(&bind_addr), &length) != 0) {
    close_fd();
    throw std::runtime_error("daemon udp getsockname failed");
  }
  port_ = ntohs(bind_addr.sin_port);
  listen_ = "127.0.0.1:" + std::to_string(port_);
  timeval timeout{};
  timeout.tv_usec = 200000;
  if (::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
    close_fd();
    throw std::runtime_error("daemon udp timeout failed");
  }
}

UdpDaemon::~UdpDaemon() {
  stop();
  close_fd();
}

void UdpDaemon::serve() {
  running_.store(true);
  while (running_.load()) {
    std::uint8_t buffer[65535];
    sockaddr_in from{};
    socklen_t from_len = sizeof(from);
    const auto got = ::recvfrom(fd_, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr*>(&from), &from_len);
    if (got < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == ETIMEDOUT) {
        continue;
      }
      break;
    }
    ::sendto(fd_, buffer, static_cast<std::size_t>(got), 0, reinterpret_cast<sockaddr*>(&from), from_len);
  }
}

void UdpDaemon::stop() { running_.store(false); }

void UdpDaemon::close_fd() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

}  // namespace pl::softai::synode::protocol
