#include "pl/softai/synode/protocol/mtu_gate.hpp"

#include <stdexcept>

namespace pl::softai::synode::protocol {

MtuGate::MtuGate(std::size_t mtu) : mtu_(mtu) {}

void MtuGate::accept(const Frame& frame) const {
  if (kHeaderBytes + frame.payload.size() > mtu_) {
    throw std::runtime_error("frame exceeds target_mtu");
  }
}

}  // namespace pl::softai::synode::protocol
