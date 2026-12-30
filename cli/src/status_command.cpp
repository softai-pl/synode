#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/status.hpp"

#include "args.hpp"
#include "daemon_record.hpp"

#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

const char* handshake_phrase(const std::string& transport) {
  struct Row {
    const char* transport;
    const char* phrase;
  };
  const Row rows[] = {
      {"simulated-quic", "simulated"},
      {"udp-quic", "udp"},
  };
  for (const Row& row : rows) {
    if (transport == row.transport) {
      return row.phrase;
    }
  }
  return "recorded";
}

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

class StatusCommand final : public Command {
 public:
  const char* name() const override { return "status"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace"});
    std::cout << render_status(workspace_of(flags));
    return 0;
  }
};

}  // namespace

std::string render_status(const std::filesystem::path& workspace) {
  const auto config = workspace / "synode.toml";
  if (!std::filesystem::is_regular_file(config)) {
    throw std::runtime_error("missing " + config.string() + ". Run synode init --profile enterprise");
  }
  const auto node_id = quoted_value(config, "id").value_or("unknown");
  const auto profile = quoted_value(config, "profile").value_or("unknown");
  std::string out = "node: " + node_id + "\nprofile: " + profile + "\n";

  const auto session = workspace / ".synode" / "session.toml";
  if (!std::filesystem::is_regular_file(session)) {
    return out + "session: not started\n" + daemon_phrase(workspace);
  }
  const auto endpoint = quoted_value(session, "core_endpoint").value_or("unknown");
  const auto mesh = quoted_value(session, "mesh").value_or("unknown");
  out += "session: recorded\ncore_endpoint: " + endpoint + "\nmesh: " + mesh + "\n";
  const auto transport = quoted_value(session, "transport");
  if (!transport) {
    return out + "transport: not connected\n" + daemon_phrase(workspace);
  }
  const auto rtt = quoted_value(session, "rtt_ms").value_or("unknown");
  out += "transport: " + *transport + "\nhandshake: " + handshake_phrase(*transport) + "\nrtt_ms: " + rtt + "\n";
  if (const auto token = quoted_value(session, "step_token")) {
    out += "step_token: " + *token + "\n";
  }
  if (const auto entropy = quoted_value(session, "step_entropy")) {
    out += "step_entropy: " + *entropy + "\n";
  }
  if (const auto policy = quoted_value(session, "exit_policy")) {
    out += "exit_policy: " + *policy + "\n";
  }
  if (const auto exit = quoted_value(session, "exit")) {
    out += "exit: " + *exit + "\n";
  }
  if (const auto connector = quoted_value(session, "connector")) {
    out += "connector: " + *connector + "\n";
  }
  if (const auto opcode = quoted_value(session, "connector_opcode")) {
    out += "connector_opcode: " + *opcode + "\n";
  }
  if (const auto bytes = quoted_value(session, "connector_payload_bytes")) {
    out += "connector_payload_bytes: " + *bytes + "\n";
  }
  return out + daemon_phrase(workspace);
}

std::unique_ptr<Command> create_status_command() { return std::make_unique<StatusCommand>(); }

}  // namespace pl::softai::synode::cli
