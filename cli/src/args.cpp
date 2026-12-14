#include "args.hpp"

#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

bool allowed_key(const std::string& key, const std::vector<const char*>& allowed) {
  for (const char* name : allowed) {
    if (key == name) {
      return true;
    }
  }
  return false;
}

}  // namespace

Flags parse_flags(const std::vector<std::string>& args, const std::vector<const char*>& allowed) {
  Flags flags;
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& token = args[i];
    if (token.rfind("--", 0) != 0 || token.size() < 3) {
      throw std::runtime_error("unexpected argument '" + token + "'");
    }
    const std::string key = token.substr(2);
    if (!allowed_key(key, allowed)) {
      throw std::runtime_error("unknown flag '--" + key + "'");
    }
    if (i + 1 >= args.size() || args[i + 1].rfind("--", 0) == 0) {
      throw std::runtime_error("flag '--" + key + "' needs a value");
    }
    if (flags.values.find(key) != flags.values.end()) {
      throw std::runtime_error("flag '--" + key + "' was given twice");
    }
    flags.values.emplace(key, args[++i]);
  }
  return flags;
}

const std::string& require_flag(const Flags& flags, const std::string& key) {
  const auto found = flags.values.find(key);
  if (found == flags.values.end() || found->second.empty()) {
    throw std::runtime_error("missing --" + key);
  }
  return found->second;
}

std::filesystem::path workspace_of(const Flags& flags) {
  const auto found = flags.values.find("workspace");
  if (found == flags.values.end()) {
    return std::filesystem::current_path();
  }
  return std::filesystem::path(found->second);
}

}  // namespace pl::softai::synode::cli
