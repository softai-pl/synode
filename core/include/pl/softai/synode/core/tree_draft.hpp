#pragma once

#include "pl/softai/synode/core/speculative_node.hpp"

#include <cstdint>

namespace pl::softai::synode::core {

// Strategy. Depth is an argument from the profile, not a mode inside the drafter.
class TreeDraft {
 public:
  virtual ~TreeDraft() = default;
  virtual SpeculativeNode draft(std::uint32_t root_token, std::uint32_t depth) const = 0;
};

class FixedBranchDraft final : public TreeDraft {
 public:
  explicit FixedBranchDraft(std::uint32_t branch_factor);
  SpeculativeNode draft(std::uint32_t root_token, std::uint32_t depth) const override;

 private:
  std::uint32_t branch_factor_;
};

}  // namespace pl::softai::synode::core
