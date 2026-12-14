#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace pl::softai::synode::core {

// Reads numeric profile data. Callers pass the numbers into strategies.
struct ProfileNumbers {
  static std::uint32_t tree_depth(const std::string& toml);
  static double exit_threshold(const std::string& toml);
  static std::size_t target_mtu(const std::string& toml);
};

}  // namespace pl::softai::synode::core
