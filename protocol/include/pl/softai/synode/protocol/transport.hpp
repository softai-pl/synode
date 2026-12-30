#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <chrono>
#include <memory>
#include <string>

namespace pl::softai::synode::protocol {

// Strategy. A UDP QUIC stack is a later type; this interface is what the session calls.
class Transport {
 public:
  virtual ~Transport() = default;
  virtual const char* name() const = 0;
  virtual Frame exchange(const Frame& request) = 0;
  virtual std::chrono::milliseconds rtt() const = 0;
};

// In-process echo. rtt() is twice the configured one-way delay and does not sleep.
std::unique_ptr<Transport> create_simulated_quic(std::chrono::milliseconds one_way);

// One UDP datagram on 127.0.0.1. This is not a QUIC handshake.
std::unique_ptr<Transport> create_udp_quic();

// UDP datagram to a loopback daemon. This is not a QUIC handshake.
std::unique_ptr<Transport> create_udp_quic_peer(const std::string& host, int port);

}  // namespace pl::softai::synode::protocol
