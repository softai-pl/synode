#pragma once

#include <cstdint>
#include <vector>

namespace pl::softai::synode::core {

// Composite: a token candidate and its child continuations.
class SpeculativeNode {
 public:
  explicit SpeculativeNode(std::uint32_t token_id);

  std::uint32_t token_id() const { return token_id_; }
  const std::vector<SpeculativeNode>& children() const { return children_; }
  void add_child(SpeculativeNode child);

 private:
  std::uint32_t token_id_;
  std::vector<SpeculativeNode> children_;
};

std::uint32_t tree_levels(const SpeculativeNode& node);

}  // namespace pl::softai::synode::core
