#include "pl/softai/synode/protocol/transport.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace pl::softai::synode::protocol {
namespace {

class UdpPeerTransport final : public Transport {
 public:
  UdpPeerTransport(const std::string& host, int port) {
    if (host != "127.0.0.1" && host != "localhost") {
      throw std::runtime_error("udp peer talks to loopback only");
    }
    fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd_ < 0) {
      throw std::runtime_error("udp peer socket failed");
    }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    local.sin_port = htons(0);
    if (::bind(fd_, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0) {
      ::close(fd_);
      throw std::runtime_error("udp peer bind failed");
    }
    timeval timeout{};
    timeout.tv_sec = 1;
    if (::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
      ::close(fd_);
      throw std::runtime_error("udp peer timeout failed");
    }
    peer_.sin_family = AF_INET;
    peer_.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    peer_.sin_port = htons(static_cast<std::uint16_t>(port));
  }

  ~UdpPeerTransport() override {
    if (fd_ >= 0) {
      ::close(fd_);
    }
  }

  const char* name() const override { return "udp-quic"; }

  Frame exchange(const Frame& request) override {
    const FrameCodec codec;
    const std::vector<std::uint8_t> bytes = codec.encode(request);
    const auto started = std::chrono::steady_clock::now();
    const auto sent = ::sendto(fd_, bytes.data(), bytes.size(), 0, reinterpret_cast<sockaddr*>(&peer_), sizeof(peer_));
    if (sent < 0 || static_cast<std::size_t>(sent) != bytes.size()) {
      throw std::runtime_error("udp peer send failed");
    }
    std::vector<std::uint8_t> buffer(65535);
    const auto got = ::recvfrom(fd_, buffer.data(), buffer.size(), 0, nullptr, nullptr);
    if (got < 0) {
      throw std::runtime_error("udp peer receive failed");
    }
    rtt_ = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started);
    return codec.decode(buffer.data(), static_cast<std::size_t>(got));
  }

  std::chrono::milliseconds rtt() const override { return rtt_; }

 private:
  int fd_{-1};
  sockaddr_in peer_{};
  std::chrono::milliseconds rtt_{0};
};

}  // namespace

std::unique_ptr<Transport> create_udp_quic_peer(const std::string& host, int port) {
  return std::make_unique<UdpPeerTransport>(host, port);
}

}  // namespace pl::softai::synode::protocol
