#include "pl/softai/synode/core/prefill.hpp"

#include <algorithm>

namespace pl::softai::synode::core {

std::vector<std::uint8_t> KvPrefill::project(const std::vector<std::uint8_t>& raw) const {
  std::vector<std::uint8_t> out;
  out.push_back(static_cast<std::uint8_t>(std::min(raw.size(), static_cast<std::size_t>(255))));
  const std::size_t kept = std::min(raw.size(), static_cast<std::size_t>(31));
  out.insert(out.end(), raw.begin(), raw.begin() + static_cast<std::ptrdiff_t>(kept));
  return out;
}

}  // namespace pl::softai::synode::core
