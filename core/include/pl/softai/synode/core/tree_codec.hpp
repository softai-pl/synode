#pragma once

#include "pl/softai/synode/core/speculative_node.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pl::softai::synode::core {

// Payload of opcode speculative_tree: token ids and child counts, not a prompt.
class TreeCodec {
 public:
  std::vector<std::uint8_t> encode(const SpeculativeNode& root) const;
  SpeculativeNode decode(const std::uint8_t* data, std::size_t size) const;
};

}  // namespace pl::softai::synode::core
