#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/protocol/daemon.hpp"

#include "args.hpp"
#include "daemon_record.hpp"

#include <csignal>
#include <filesystem>
#include <iostream>
#include <unistd.h>

namespace pl::softai::synode::cli {
namespace {

pl::softai::synode::protocol::UdpDaemon* active_daemon = nullptr;

void stop_daemon(int) {
  if (active_daemon != nullptr) {
    active_daemon->stop();
  }
}

class DaemonCommand final : public Command {
 public:
  const char* name() const override { return "daemon"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace", "listen"});
    const auto workspace = workspace_of(flags);
    const auto listen = flags.values.count("listen") == 0 ? std::string("127.0.0.1:7433") : flags.values.at("listen");
    pl::softai::synode::protocol::UdpDaemon daemon(listen);
    write_daemon_record(workspace, DaemonRecord{daemon.listen(), static_cast<int>(::getpid())});
    active_daemon = &daemon;
    std::signal(SIGINT, stop_daemon);
    std::signal(SIGTERM, stop_daemon);
    std::cout << "daemon: " << daemon.listen() << '\n';
    daemon.serve();
    active_daemon = nullptr;
    std::filesystem::remove(workspace / ".synode" / "daemon.toml");
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_daemon_command() { return std::make_unique<DaemonCommand>(); }

}  // namespace pl::softai::synode::cli
