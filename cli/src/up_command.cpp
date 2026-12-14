#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/endpoint.hpp"
#include "pl/softai/synode/cli/mesh.hpp"

#include "args.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

class UpCommand final : public Command {
 public:
  const char* name() const override { return "up"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"core-endpoint", "mesh", "workspace"});
    const std::string& endpoint_text = require_flag(flags, "core-endpoint");
    const std::string& mesh_name = require_flag(flags, "mesh");
    const auto endpoint = QuicEndpoint::parse(endpoint_text);
    if (!endpoint) {
      throw std::runtime_error("core endpoint must be a quic:// URL");
    }

    MeshCatalog meshes;
    register_mesh_strategies(meshes);
    const auto mesh = meshes.create(mesh_name);
    if (!mesh) {
      throw std::runtime_error("unknown mesh '" + mesh_name + "'. meshes: " + meshes.names());
    }

    const auto workspace = workspace_of(flags);
    const auto config = workspace / "synode.toml";
    if (!std::filesystem::is_regular_file(config)) {
      throw std::runtime_error("missing " + config.string() + ". Run synode init --profile enterprise");
    }

    const auto session_dir = workspace / ".synode";
    std::filesystem::create_directories(session_dir);
    const auto session = session_dir / "session.toml";
    std::ofstream out(session);
    if (!out) {
      throw std::runtime_error("cannot write " + session.string());
    }
    out << "core_endpoint = \"" << endpoint->text() << "\"\n";
    out << "mesh = \"" << mesh->name() << "\"\n";
    std::cout << "session recorded; daemon: not running\n";
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_up_command() { return std::make_unique<UpCommand>(); }

}  // namespace pl::softai::synode::cli
