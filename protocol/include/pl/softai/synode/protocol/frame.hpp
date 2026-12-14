#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pl::softai::synode::protocol {

// Little-endian bytes 'S','Y','N','D'. The codec does not branch on opcode.
constexpr std::uint32_t kMagic = 0x444E5953u;
constexpr std::uint16_t kVersion = 1;
constexpr std::size_t kHeaderBytes = 12;

struct Frame {
  std::uint16_t version{kVersion};
  std::uint16_t opcode{0};
  std::vector<std::uint8_t> payload;
};

// Envelope codec. Payload bytes are opaque; opcode handlers live in OpcodeCatalog.
class FrameCodec {
 public:
  std::vector<std::uint8_t> encode(const Frame& frame) const;
  Frame decode(const std::uint8_t* data, std::size_t size) const;
};

}  // namespace pl::softai::synode::protocol
