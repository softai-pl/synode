#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/console.hpp"

#include "args.hpp"

#include <chrono>
#include <iostream>
#include <thread>

namespace pl::softai::synode::cli {
namespace {

class ConsoleCommand final : public Command {
 public:
  const char* name() const override { return "console"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace", "listen"});
    const auto listen = flags.values.count("listen") == 0 ? std::string("127.0.0.1:7474") : flags.values.at("listen");
    ConsoleServer server(workspace_of(flags), listen);
    server.start();
    std::cout << "console: http://127.0.0.1:" << server.port() << '\n';
    while (true) {
      std::this_thread::sleep_for(std::chrono::hours(24));
    }
  }
};

}  // namespace

std::unique_ptr<Command> create_console_command() { return std::make_unique<ConsoleCommand>(); }

}  // namespace pl::softai::synode::cli
