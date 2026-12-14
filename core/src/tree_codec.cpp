#include "pl/softai/synode/core/tree_codec.hpp"

#include <stdexcept>

namespace pl::softai::synode::core {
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
  return static_cast<std::uint32_t>(data[0]) | (static_cast<std::uint32_t>(data[1]) << 8) |
         (static_cast<std::uint32_t>(data[2]) << 16) | (static_cast<std::uint32_t>(data[3]) << 24);
}

class Cursor {
 public:
  Cursor(const std::uint8_t* data, std::size_t size) : data_(data), size_(size) {}

  std::uint32_t u32() {
    need(4);
    const std::uint32_t value = read_u32(data_ + at_);
    at_ += 4;
    return value;
  }

  std::uint16_t u16() {
    need(2);
    const std::uint16_t value = read_u16(data_ + at_);
    at_ += 2;
    return value;
  }

  bool done() const { return at_ == size_; }

 private:
  void need(std::size_t n) const {
    if (at_ + n > size_) {
      throw std::runtime_error("speculative tree payload is truncated");
    }
  }

  const std::uint8_t* data_;
  std::size_t size_;
  std::size_t at_{0};
};

void encode_node(std::vector<std::uint8_t>& out, const SpeculativeNode& node) {
  if (node.children().size() > 0xffffu) {
    throw std::runtime_error("speculative node has too many children");
  }
  append_u32(out, node.token_id());
  append_u16(out, static_cast<std::uint16_t>(node.children().size()));
  for (const SpeculativeNode& child : node.children()) {
    encode_node(out, child);
  }
}

SpeculativeNode decode_node(Cursor& cursor) {
  SpeculativeNode node(cursor.u32());
  const std::uint16_t children = cursor.u16();
  for (std::uint16_t i = 0; i < children; ++i) {
    node.add_child(decode_node(cursor));
  }
  return node;
}

}  // namespace

std::vector<std::uint8_t> TreeCodec::encode(const SpeculativeNode& root) const {
  std::vector<std::uint8_t> out;
  encode_node(out, root);
  return out;
}

SpeculativeNode TreeCodec::decode(const std::uint8_t* data, std::size_t size) const {
  if (data == nullptr) {
    throw std::runtime_error("speculative tree payload is missing");
  }
  Cursor cursor(data, size);
  SpeculativeNode root = decode_node(cursor);
  if (!cursor.done()) {
    throw std::runtime_error("speculative tree payload has trailing bytes");
  }
  return root;
}

}  // namespace pl::softai::synode::core
