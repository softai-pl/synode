#include "pl/softai/synode/protocol/frame.hpp"

#include <stdexcept>

namespace pl::softai::synode::protocol {
namespace {

void append_u16(std::vector<std::uint8_t>& out, std::uint16_t value) {
  out.push_back(static_cast<std::uint8_t>(value & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
  out.push_back(static_cast<std::uint8_t>(value & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xffu));
}

std::uint16_t read_u16(const std::uint8_t* data) {
  return static_cast<std::uint16_t>(data[0] | (static_cast<std::uint16_t>(data[1]) << 8));
}

std::uint32_t read_u32(const std::uint8_t* data) {
  return static_cast<std::uint32_t>(data[0]) |
         (static_cast<std::uint32_t>(data[1]) << 8) |
         (static_cast<std::uint32_t>(data[2]) << 16) |
         (static_cast<std::uint32_t>(data[3]) << 24);
}

}  // namespace

std::vector<std::uint8_t> FrameCodec::encode(const Frame& frame) const {
  if (frame.payload.size() > 0xffffffffu) {
    throw std::runtime_error("synaptic payload exceeds uint32 length");
  }
  std::vector<std::uint8_t> out;
  out.reserve(kHeaderBytes + frame.payload.size());
  append_u32(out, kMagic);
  append_u16(out, frame.version);
  append_u16(out, frame.opcode);
  append_u32(out, static_cast<std::uint32_t>(frame.payload.size()));
  out.insert(out.end(), frame.payload.begin(), frame.payload.end());
  return out;
}

Frame FrameCodec::decode(const std::uint8_t* data, std::size_t size) const {
  if (data == nullptr || size < kHeaderBytes) {
    throw std::runtime_error("synaptic frame shorter than header");
  }
  const std::uint32_t magic = read_u32(data);
  if (magic != kMagic) {
    throw std::runtime_error("synaptic frame has a bad magic");
  }
  Frame frame;
  frame.version = read_u16(data + 4);
  frame.opcode = read_u16(data + 6);
  const std::uint32_t payload_len = read_u32(data + 8);
  if (size != kHeaderBytes + static_cast<std::size_t>(payload_len)) {
    throw std::runtime_error("synaptic payload length does not match the buffer");
  }
  frame.payload.assign(data + kHeaderBytes, data + size);
  return frame;
}

}  // namespace pl::softai::synode::protocol
