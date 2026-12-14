#include "pl/softai/synode/core/tree_draft.hpp"

#include <stdexcept>

namespace pl::softai::synode::core {

FixedBranchDraft::FixedBranchDraft(std::uint32_t branch_factor) : branch_factor_(branch_factor) {
  if (branch_factor_ == 0) {
    throw std::runtime_error("branch factor must be at least 1");
  }
}

SpeculativeNode FixedBranchDraft::draft(std::uint32_t root_token, std::uint32_t depth) const {
  SpeculativeNode node(root_token);
  if (depth <= 1) {
    return node;
  }
  for (std::uint32_t i = 0; i < branch_factor_; ++i) {
    node.add_child(draft(root_token * branch_factor_ + i + 1, depth - 1));
  }
  return node;
}

}  // namespace pl::softai::synode::core
