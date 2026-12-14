#include "pl/softai/synode/protocol/transport.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <thread>
#include <vector>

namespace pl::softai::synode::protocol {
namespace {

int open_loopback() {
  const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    throw std::runtime_error("udp socket failed");
  }
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(0);
  if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
    ::close(fd);
    throw std::runtime_error("udp bind failed");
  }
  return fd;
}

class UdpQuicTransport final : public Transport {
 public:
  UdpQuicTransport() {
    try {
      echo_fd_ = open_loopback();
      client_fd_ = open_loopback();
      socklen_t length = sizeof(echo_addr_);
      if (::getsockname(echo_fd_, reinterpret_cast<sockaddr*>(&echo_addr_), &length) != 0) {
        throw std::runtime_error("udp getsockname failed");
      }
      timeval timeout{};
      timeout.tv_sec = 1;
      if (::setsockopt(client_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
        throw std::runtime_error("udp receive timeout failed");
      }
      timeval echo_timeout{};
      echo_timeout.tv_usec = 200000;
      if (::setsockopt(echo_fd_, SOL_SOCKET, SO_RCVTIMEO, &echo_timeout, sizeof(echo_timeout)) != 0) {
        throw std::runtime_error("udp echo timeout failed");
      }
      running_.store(true);
      echo_ = std::thread([this] { echo_loop(); });
    } catch (...) {
      close_fds();
      throw;
    }
  }

  ~UdpQuicTransport() override {
    running_.store(false);
    if (echo_fd_ >= 0) {
      ::shutdown(echo_fd_, SHUT_RDWR);
    }
    if (echo_.joinable()) {
      echo_.join();
    }
    close_fds();
  }

  const char* name() const override { return "udp-quic"; }

  Frame exchange(const Frame& request) override {
    const FrameCodec codec;
    const std::vector<std::uint8_t> bytes = codec.encode(request);
    const auto started = std::chrono::steady_clock::now();
    const auto sent = ::sendto(client_fd_, bytes.data(), bytes.size(), 0,
                               reinterpret_cast<sockaddr*>(&echo_addr_), sizeof(echo_addr_));
    if (sent < 0 || static_cast<std::size_t>(sent) != bytes.size()) {
      throw std::runtime_error("udp send failed");
    }
    std::vector<std::uint8_t> buffer(65535);
    const auto got = ::recvfrom(client_fd_, buffer.data(), buffer.size(), 0, nullptr, nullptr);
    if (got < 0) {
      throw std::runtime_error("udp receive failed");
    }
    rtt_ = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started);
    return codec.decode(buffer.data(), static_cast<std::size_t>(got));
  }

  std::chrono::milliseconds rtt() const override { return rtt_; }

 private:
  void echo_loop() {
    while (running_.load()) {
      std::uint8_t buffer[65535];
      sockaddr_in from{};
      socklen_t from_len = sizeof(from);
      const auto got = ::recvfrom(echo_fd_, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr*>(&from), &from_len);
      if (got < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == ETIMEDOUT) {
          continue;
        }
        break;
      }
      ::sendto(echo_fd_, buffer, static_cast<std::size_t>(got), 0, reinterpret_cast<sockaddr*>(&from), from_len);
    }
  }

  void close_fds() {
    if (echo_fd_ >= 0) {
      ::close(echo_fd_);
      echo_fd_ = -1;
    }
    if (client_fd_ >= 0) {
      ::close(client_fd_);
      client_fd_ = -1;
    }
  }

  int echo_fd_{-1};
  int client_fd_{-1};
  sockaddr_in echo_addr_{};
  std::atomic<bool> running_{false};
  std::thread echo_;
  std::chrono::milliseconds rtt_{0};
};

}  // namespace

std::unique_ptr<Transport> create_udp_quic() { return std::make_unique<UdpQuicTransport>(); }

}  // namespace pl::softai::synode::protocol
