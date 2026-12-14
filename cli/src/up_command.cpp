#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/endpoint.hpp"
#include "pl/softai/synode/cli/mesh.hpp"
#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/protocol/transport.hpp"

#include "args.hpp"

#include <chrono>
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
    out.flush();
    if (!out) {
      throw std::runtime_error("cannot write " + session.string());
    }
    out.close();

    pl::softai::synode::protocol::OpcodeCatalog opcodes;
    pl::softai::synode::protocol::register_standard_opcodes(opcodes);
    const auto* query = opcodes.find_by_name("status_query");
    if (query == nullptr) {
      throw std::runtime_error("status_query opcode is not registered");
    }
    pl::softai::synode::protocol::Frame request;
    request.opcode = query->code();
    const auto transport = pl::softai::synode::protocol::create_simulated_quic(std::chrono::milliseconds{0});
    const auto reply = transport->exchange(request);
    if (reply.opcode != request.opcode || reply.payload != request.payload) {
      throw std::runtime_error("simulated quic handshake did not echo status_query");
    }

    std::ofstream linked(session, std::ios::app);
    if (!linked) {
      throw std::runtime_error("cannot write " + session.string());
    }
    linked << "transport = \"" << transport->name() << "\"\n";
    linked << "rtt_ms = \"" << transport->rtt().count() << "\"\n";
    std::cout << "session recorded; transport: " << transport->name() << "; daemon: not running\n";
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_up_command() { return std::make_unique<UpCommand>(); }

}  // namespace pl::softai::synode::cli
