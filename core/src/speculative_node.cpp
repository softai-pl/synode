#include "pl/softai/synode/core/speculative_node.hpp"

#include <algorithm>

namespace pl::softai::synode::core {

SpeculativeNode::SpeculativeNode(std::uint32_t token_id) : token_id_(token_id) {}

void SpeculativeNode::add_child(SpeculativeNode child) { children_.push_back(std::move(child)); }

std::uint32_t tree_levels(const SpeculativeNode& node) {
  std::uint32_t levels = 1;
  for (const SpeculativeNode& child : node.children()) {
    levels = std::max(levels, static_cast<std::uint32_t>(1) + tree_levels(child));
  }
  return levels;
}

}  // namespace pl::softai::synode::core
