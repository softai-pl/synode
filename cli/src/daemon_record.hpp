#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace pl::softai::synode::cli {

struct DaemonRecord {
  std::string listen;
  int pid{0};
};

void write_daemon_record(const std::filesystem::path& workspace, const DaemonRecord& record);
std::optional<DaemonRecord> read_daemon_record(const std::filesystem::path& workspace);
bool daemon_running(const std::filesystem::path& workspace);
std::string daemon_phrase(const std::filesystem::path& workspace);

}  // namespace pl::softai::synode::cli
