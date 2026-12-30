#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/status.hpp"
#include "pl/softai/synode/protocol/daemon.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <unistd.h>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return 1;
}

}  // namespace

int main() {
  using pl::softai::synode::cli::CommandCatalog;
  using pl::softai::synode::cli::register_commands;
  using pl::softai::synode::cli::render_status;
  using pl::softai::synode::protocol::UdpDaemon;

  CommandCatalog commands;
  register_commands(commands);
  if (commands.create("daemon") == nullptr) {
    return fail("daemon command is missing");
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-daemon-test";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace);
  if (commands.create("init")->run({"--profile", "enterprise", "--workspace", workspace.string()}) != 0) {
    return fail("init failed");
  }

  UdpDaemon daemon("127.0.0.1:0");
  std::thread worker([&daemon] { daemon.serve(); });
  std::filesystem::create_directories(workspace / ".synode");
  {
    std::ofstream record(workspace / ".synode" / "daemon.toml");
    record << "listen = \"" << daemon.listen() << "\"\n";
    record << "pid = \"" << ::getpid() << "\"\n";
  }
  if (commands.create("up")->run({"--core-endpoint", "quic://core.softai.internal:4433", "--mesh", "peer",
                                  "--workspace", workspace.string()}) != 0) {
    daemon.stop();
    worker.join();
    return fail("up with a live daemon failed");
  }
  const std::string status = render_status(workspace);
  daemon.stop();
  worker.join();
  std::filesystem::remove_all(workspace);
  if (status.find("transport: udp-quic") == std::string::npos ||
      status.find("handshake: udp") == std::string::npos ||
      status.find("daemon: running") == std::string::npos) {
    return fail("status did not report the loopback daemon\n" + status);
  }
  return 0;
}
