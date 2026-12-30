#pragma once

#include <filesystem>
#include <string>

namespace pl::softai::synode::cli {

// Reads synode.toml, session.toml, and daemon.toml. Reports the daemon only when its pid is alive.
std::string render_status(const std::filesystem::path& workspace);

}  // namespace pl::softai::synode::cli
