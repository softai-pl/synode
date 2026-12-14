#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

struct Flags {
  std::map<std::string, std::string> values;
};

Flags parse_flags(const std::vector<std::string>& args, const std::vector<const char*>& allowed);
const std::string& require_flag(const Flags& flags, const std::string& key);
std::filesystem::path workspace_of(const Flags& flags);

}  // namespace pl::softai::synode::cli
