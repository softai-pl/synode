#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/endpoint.hpp"
#include "pl/softai/synode/cli/mesh.hpp"
#include "pl/softai/synode/core/early_exit.hpp"
#include "pl/softai/synode/core/local_step.hpp"
#include "pl/softai/synode/core/profile_numbers.hpp"
#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/protocol/transport.hpp"

#include "args.hpp"
#include "daemon_record.hpp"
#include "exit_record.hpp"
#include "session_transport.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

class UpCommand final : public Command {
 public:
  const char* name() const override { return "up"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"core-endpoint", "mesh", "workspace", "connector"});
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

    pl::softai::synode::protocol::OpcodeCatalog opcodes;
    pl::softai::synode::protocol::register_standard_opcodes(opcodes);
    const auto* query = opcodes.find_by_name("status_query");
    if (query == nullptr) {
      throw std::runtime_error("status_query opcode is not registered");
    }
    pl::softai::synode::protocol::Frame request;
    request.opcode = query->code();
    const auto transport = open_session_transport(workspace);
    const auto reply = transport->exchange(request);
    if (reply.opcode != request.opcode || reply.payload != request.payload) {
      throw std::runtime_error(std::string(transport->name()) + " handshake did not echo status_query");
    }

    std::ifstream profile_in(config);
    const std::string profile_toml((std::istreambuf_iterator<char>(profile_in)), std::istreambuf_iterator<char>());
    const double threshold = pl::softai::synode::core::ProfileNumbers::exit_threshold(profile_toml);
    const std::uint32_t depth = pl::softai::synode::core::ProfileNumbers::tree_depth(profile_toml);
    const auto steps = pl::softai::synode::core::open_step_source(workspace, depth);
    const auto step = steps->current();
    std::string weights;
    if (const char* env = std::getenv("SYNODE_NEURO_WEIGHTS")) {
      weights = env;
    } else {
      weights = (session_dir / "split.weights").string();
    }
    const auto policy = pl::softai::synode::core::open_exit_policy(weights, threshold);
    const auto* speculative = opcodes.find_by_name("speculative_tree");
    pl::softai::synode::protocol::Frame remote;
    if (speculative != nullptr) {
      remote.opcode = speculative->code();
    }
    const auto decision = policy->decide(step.entropy, step.token, remote);
    const auto recorded = record_exit(*decision, flags.values.count("connector") == 0 ? "" : flags.values.at("connector"));
    pl::softai::synode::core::write_step(workspace, step);

    const auto pending = session_dir / "session.toml.pending";
    std::ofstream linked(pending);
    if (!linked) {
      throw std::runtime_error("cannot write " + pending.string());
    }
    linked << "core_endpoint = \"" << endpoint->text() << "\"\n";
    linked << "mesh = \"" << mesh->name() << "\"\n";
    linked << "transport = \"" << transport->name() << "\"\n";
    linked << "rtt_ms = \"" << transport->rtt().count() << "\"\n";
    linked << "step_token = \"" << step.token << "\"\n";
    linked << "step_entropy = \"" << step.entropy << "\"\n";
    linked << "exit_policy = \"" << (std::filesystem::is_regular_file(weights) ? "neuro" : "threshold") << "\"\n";
    linked << "exit = \"" << recorded.exit << "\"\n";
    if (!recorded.connector.empty()) {
      linked << "connector = \"" << recorded.connector << "\"\n";
      linked << "connector_opcode = \"" << recorded.connector_opcode << "\"\n";
      linked << "connector_payload_bytes = \"" << recorded.connector_payload_bytes << "\"\n";
    }
    linked.flush();
    if (!linked) {
      throw std::runtime_error("cannot write " + pending.string());
    }
    linked.close();
    std::filesystem::rename(pending, session);
    std::cout << "session recorded; transport: " << transport->name() << "; token: " << step.token
              << "; entropy: " << step.entropy << "; exit: " << recorded.exit;
    if (!recorded.connector.empty()) {
      std::cout << "; connector: " << recorded.connector;
    }
    std::cout << "; " << daemon_phrase(workspace);
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_up_command() { return std::make_unique<UpCommand>(); }

}  // namespace pl::softai::synode::cli
