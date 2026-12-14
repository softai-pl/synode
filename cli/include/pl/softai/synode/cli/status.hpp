#pragma once

#include <filesystem>
#include <string>

namespace pl::softai::synode::cli {

// Reads synode.toml and .synode/session.toml. Does not claim the daemon is up.
std::string render_status(const std::filesystem::path& workspace);

}  // namespace pl::softai::synode::cli
