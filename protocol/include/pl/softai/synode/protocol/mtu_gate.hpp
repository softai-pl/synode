#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <cstddef>

namespace pl::softai::synode::protocol {

// Rejects a frame whose header plus payload exceed the profile MTU.
// FrameCodec does not know this type.
class MtuGate {
 public:
  explicit MtuGate(std::size_t mtu);
  void accept(const Frame& frame) const;

 private:
  std::size_t mtu_;
};

}  // namespace pl::softai::synode::protocol
