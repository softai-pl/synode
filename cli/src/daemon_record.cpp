#include "daemon_record.hpp"

#include <fstream>
#include <signal.h>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

std::optional<std::string> quoted_value(const std::filesystem::path& path, const std::string& key) {
  std::ifstream in(path);
  if (!in) {
    return std::nullopt;
  }
  const std::string prefix = key + " = \"";
  std::string line;
  while (std::getline(in, line)) {
    if (line.rfind(prefix, 0) != 0 || line.size() < prefix.size() + 1 || line.back() != '"') {
      continue;
    }
    return line.substr(prefix.size(), line.size() - prefix.size() - 1);
  }
  return std::nullopt;
}

}  // namespace

void write_daemon_record(const std::filesystem::path& workspace, const DaemonRecord& record) {
  const auto dir = workspace / ".synode";
  std::filesystem::create_directories(dir);
  const auto path = dir / "daemon.toml";
  std::ofstream out(path);
  if (!out) {
    throw std::runtime_error("cannot write " + path.string());
  }
  out << "listen = \"" << record.listen << "\"\n";
  out << "pid = \"" << record.pid << "\"\n";
}

std::optional<DaemonRecord> read_daemon_record(const std::filesystem::path& workspace) {
  const auto path = workspace / ".synode" / "daemon.toml";
  const auto listen = quoted_value(path, "listen");
  const auto pid = quoted_value(path, "pid");
  if (!listen || !pid) {
    return std::nullopt;
  }
  return DaemonRecord{*listen, std::stoi(*pid)};
}

bool daemon_running(const std::filesystem::path& workspace) {
  const auto record = read_daemon_record(workspace);
  if (!record || record->pid <= 0) {
    return false;
  }
  return ::kill(record->pid, 0) == 0;
}

std::string daemon_phrase(const std::filesystem::path& workspace) {
  if (!daemon_running(workspace)) {
    return "daemon: not running\n";
  }
  const auto record = read_daemon_record(workspace);
  return "daemon: running\ndaemon_listen: " + record->listen + "\n";
}

}  // namespace pl::softai::synode::cli
