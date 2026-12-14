#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/device.hpp"
#include "pl/softai/synode/cli/profile.hpp"

#include "args.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

class InitCommand final : public Command {
 public:
  const char* name() const override { return "init"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"profile", "workspace"});
    const std::string& profile_name = require_flag(flags, "profile");
    ProfileCatalog profiles;
    register_profiles(profiles);
    const auto profile = profiles.create(profile_name);
    if (!profile) {
      throw std::runtime_error("unknown profile '" + profile_name + "'. profiles: " + profiles.names());
    }
    DeviceCatalog devices;
    register_devices(devices);
    const auto device = devices.select();
    if (!device) {
      throw std::runtime_error("no compute device");
    }
    profile->use_device(device->name());

    const auto workspace = workspace_of(flags);
    std::filesystem::create_directories(workspace);
    const auto path = workspace / "synode.toml";
    if (std::filesystem::exists(path)) {
      throw std::runtime_error(path.string() + " already exists");
    }
    std::ofstream out(path);
    if (!out) {
      throw std::runtime_error("cannot write " + path.string());
    }
    out << profile->toml();
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_init_command() { return std::make_unique<InitCommand>(); }

}  // namespace pl::softai::synode::cli
