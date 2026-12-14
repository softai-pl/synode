#include "pl/softai/synode/mesh/sealed.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace pl::softai::synode::mesh {
namespace {

pl::softai::synode::protocol::Frame mask(const pl::softai::synode::protocol::Frame& frame) {
  pl::softai::synode::protocol::Frame out = frame;
  for (std::uint8_t& byte : out.payload) {
    byte = static_cast<std::uint8_t>(byte ^ 0xA5u);
  }
  return out;
}

}  // namespace

pl::softai::synode::protocol::Frame MaskSeal::close(const pl::softai::synode::protocol::Frame& plain) const {
  return mask(plain);
}

pl::softai::synode::protocol::Frame MaskSeal::open(const pl::softai::synode::protocol::Frame& closed) const {
  return mask(closed);
}

void RejectLocalPath::admit(const pl::softai::synode::protocol::Frame& frame) const {
  const std::string text(frame.payload.begin(), frame.payload.end());
  if (text.find('/') != std::string::npos) {
    throw std::runtime_error("payload contains a local path");
  }
}

SealedExchange::SealedExchange(const FrameSeal& seal, const PayloadRule& rule, const DirectExchange& direct)
    : seal_(seal), rule_(rule), direct_(direct) {}

pl::softai::synode::protocol::Frame SealedExchange::send(const LocalPeer& from, const LocalPeer& to,
                                                        const pl::softai::synode::protocol::Frame& frame) const {
  rule_.admit(frame);
  const auto sealed = seal_.close(frame);
  const auto reply = direct_.send(from, to, sealed);
  return seal_.open(reply);
}

}  // namespace pl::softai::synode::mesh
