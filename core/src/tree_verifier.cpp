#include "pl/softai/synode/core/tree_verifier.hpp"

namespace pl::softai::synode::core {

bool SinglePassVerifier::verify(const SpeculativeNode& root, std::uint32_t expected_levels) const {
  return tree_levels(root) == expected_levels;
}

}  // namespace pl::softai::synode::core
