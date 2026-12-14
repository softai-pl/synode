#include "pl/softai/synode/core/profile_numbers.hpp"

#include <stdexcept>

namespace pl::softai::synode::core {
namespace {

std::string value_after(const std::string& toml, const std::string& key) {
  const std::string prefix = key + " = ";
  const auto at = toml.find(prefix);
  if (at == std::string::npos) {
    throw std::runtime_error("profile is missing " + key);
  }
  const auto start = at + prefix.size();
  const auto end = toml.find('\n', start);
  return toml.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

}  // namespace

std::uint32_t ProfileNumbers::tree_depth(const std::string& toml) {
  return static_cast<std::uint32_t>(std::stoul(value_after(toml, "speculative_tree_depth")));
}

double ProfileNumbers::exit_threshold(const std::string& toml) {
  return std::stod(value_after(toml, "early_exit_entropy_threshold"));
}

std::size_t ProfileNumbers::target_mtu(const std::string& toml) {
  return static_cast<std::size_t>(std::stoul(value_after(toml, "target_mtu")));
}

}  // namespace pl::softai::synode::core
