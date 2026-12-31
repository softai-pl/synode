#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pl::softai::synode::protocol {

// Strategy: the same Frame value encoded as the FlatBuffers schema from synaptic.fbs.
class FlatFrameCodec {
 public:
  std::vector<std::uint8_t> encode(const Frame& frame) const;
  Frame decode(const std::uint8_t* data, std::size_t size) const;
};

}  // namespace pl::softai::synode::protocol
