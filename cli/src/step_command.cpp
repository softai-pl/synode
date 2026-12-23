#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/core/local_step.hpp"
#include "pl/softai/synode/core/profile_numbers.hpp"

#include "args.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

class StepCommand final : public Command {
 public:
  const char* name() const override { return "step"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace", "token", "entropy"});
    const auto workspace = workspace_of(flags);
    const auto config = workspace / "synode.toml";
    if (!std::filesystem::is_regular_file(config)) {
      throw std::runtime_error("missing " + config.string() + ". Run synode init --profile enterprise");
    }

    pl::softai::synode::core::DecodeStep step;
    const auto token = flags.values.find("token");
    const auto entropy = flags.values.find("entropy");
    if (token != flags.values.end() || entropy != flags.values.end()) {
      if (token == flags.values.end() || entropy == flags.values.end()) {
        throw std::runtime_error("recorded step needs both --token and --entropy");
      }
      step.token = static_cast<std::uint32_t>(std::stoul(token->second));
      step.entropy = std::stod(entropy->second);
    } else {
      std::ifstream profile_in(config);
      const std::string profile_toml((std::istreambuf_iterator<char>(profile_in)), std::istreambuf_iterator<char>());
      const auto depth = pl::softai::synode::core::ProfileNumbers::tree_depth(profile_toml);
      step = pl::softai::synode::core::open_step_source(workspace, depth)->current();
    }
    pl::softai::synode::core::write_step(workspace, step);
    std::cout << "step recorded; token: " << step.token << "; entropy: " << step.entropy << '\n';
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_step_command() { return std::make_unique<StepCommand>(); }

}  // namespace pl::softai::synode::cli
