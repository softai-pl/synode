#pragma once

#include "pl/softai/synode/core/speculative_node.hpp"

#include <cstdint>

namespace pl::softai::synode::core {

// One walk over the tree. This is the CPU stand-in for a single verification pass.
class SinglePassVerifier {
 public:
  bool verify(const SpeculativeNode& root, std::uint32_t expected_levels) const;
};

}  // namespace pl::softai::synode::core
