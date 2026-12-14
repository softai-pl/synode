#pragma once

#include <cstdint>
#include <vector>

namespace pl::softai::synode::core {

// Local projection of a document into a short byte string. Not a copy of the source.
class KvPrefill {
 public:
  std::vector<std::uint8_t> project(const std::vector<std::uint8_t>& raw) const;
};

}  // namespace pl::softai::synode::core
