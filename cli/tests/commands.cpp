#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/device.hpp"
#include "pl/softai/synode/cli/endpoint.hpp"
#include "pl/softai/synode/cli/mesh.hpp"
#include "pl/softai/synode/cli/status.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return 1;
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

int main() {
  using pl::softai::synode::cli::CommandCatalog;
  using pl::softai::synode::cli::DeviceCatalog;
  using pl::softai::synode::cli::MeshCatalog;
  using pl::softai::synode::cli::QuicEndpoint;
  using pl::softai::synode::cli::register_commands;
  using pl::softai::synode::cli::register_devices;
  using pl::softai::synode::cli::register_mesh_strategies;
  using pl::softai::synode::cli::render_status;

  if (QuicEndpoint::parse("quic://core.softai.internal:4433") == nullptr ||
      QuicEndpoint::parse("https://core.softai.internal") != nullptr ||
      QuicEndpoint::parse("quic://") != nullptr) {
    return fail("quic endpoint parser rejected a valid URL or accepted a bad one");
  }

  MeshCatalog meshes;
  register_mesh_strategies(meshes);
  if (meshes.create("peer") == nullptr || meshes.create("idle") == nullptr ||
      meshes.create("enabled") != nullptr) {
    return fail("mesh catalog did not expose peer and idle only");
  }

  CommandCatalog commands;
  register_commands(commands);
  if (commands.create("init") == nullptr || commands.create("up") == nullptr ||
      commands.create("status") == nullptr || commands.create("step") == nullptr ||
      commands.create("console") == nullptr || commands.create("daemon") == nullptr ||
      commands.create("align") == nullptr ||
      commands.create("enable-mesh") != nullptr) {
    return fail("command catalog is missing init, up, status, step, console, daemon, or align");
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-cli-test";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace);

  const auto init = commands.create("init");
  if (init->run({"--profile", "enterprise", "--workspace", workspace.string()}) != 0) {
    return fail("init failed");
  }
  const auto toml = read_file(workspace / "synode.toml");
  if (toml.find("profile = \"enterprise\"") == std::string::npos || toml.find("enabled") != std::string::npos) {
    return fail("enterprise profile did not write the expected document");
  }
  DeviceCatalog devices;
  register_devices(devices);
  const auto device = devices.select();
  const bool cuda_files = std::filesystem::exists("/usr/bin/nvidia-smi") ||
                          std::filesystem::exists("/usr/local/cuda/version.json");
  if (!device) {
    return fail("probe returned no device");
  }
  const std::string device_name = device->name();
  if (toml.find("device = \"" + device_name + "\"") == std::string::npos) {
    return fail("init did not write the probed device " + device_name);
  }
  if (!cuda_files && device_name != "cpu" && device_name != "metal") {
    return fail("machine without cuda was forced to " + device_name);
  }
  try {
    init->run({"--profile", "enterprise", "--workspace", workspace.string()});
    return fail("second init overwrote synode.toml");
  } catch (const std::runtime_error&) {
  }
  try {
    commands.create("init")->run({"--profile", "lab", "--workspace", workspace.string()});
    return fail("unknown profile was accepted");
  } catch (const std::runtime_error&) {
  }

  const auto step = commands.create("step");
  if (step->run({"--workspace", workspace.string(), "--token", "11", "--entropy", "0.10"}) != 0) {
    return fail("step failed");
  }
  const auto recorded_file = read_file(workspace / ".synode" / "step.toml");
  if (recorded_file.find("token = 11") == std::string::npos || recorded_file.find("entropy = 0.1") == std::string::npos) {
    return fail("step did not write the local decode step\n" + recorded_file);
  }

  const auto up = commands.create("up");
  if (up->run({"--core-endpoint", "quic://core.softai.internal:4433", "--mesh", "peer", "--workspace",
               workspace.string()}) != 0) {
    return fail("up failed");
  }
  const std::string started = render_status(workspace);
  if (started.find("session: recorded") == std::string::npos ||
      started.find("core_endpoint: quic://core.softai.internal:4433") == std::string::npos ||
      started.find("mesh: peer") == std::string::npos ||
      started.find("transport: simulated-quic") == std::string::npos ||
      started.find("handshake: simulated") == std::string::npos ||
      started.find("rtt_ms: 0") == std::string::npos ||
      started.find("step_token: 11") == std::string::npos ||
      started.find("step_entropy: 0.1") == std::string::npos ||
      started.find("exit_policy: threshold") == std::string::npos ||
      started.find("exit: local") == std::string::npos ||
      started.find("connector:") != std::string::npos ||
      started.find("daemon: not running") == std::string::npos) {
    return fail("status did not report the simulated quic handshake\n" + started);
  }
  std::filesystem::remove(workspace / ".synode" / "step.toml");
  if (up->run({"--core-endpoint", "quic://core.softai.internal:4433", "--mesh", "peer", "--workspace",
               workspace.string()}) != 0) {
    return fail("up without a recorded local step failed");
  }
  const std::string drafted = render_status(workspace);
  if (drafted.find("step_token: 1") == std::string::npos || drafted.find("exit: remote") == std::string::npos ||
      drafted.find("connector: loopback") == std::string::npos ||
      drafted.find("connector_payload_bytes: 0") == std::string::npos) {
    return fail("status did not draft the local root token\n" + drafted);
  }
  try {
    up->run({"--core-endpoint", "quic://core.softai.internal:4433", "--mesh", "peer", "--workspace",
             workspace.string(), "--connector", "google"});
    return fail("unlinked google connector was accepted");
  } catch (const std::runtime_error&) {
  }
  if (!std::filesystem::is_regular_file(workspace / ".synode" / "step.toml")) {
    return fail("up did not persist the drafted local step");
  }
  {
    std::ofstream session(workspace / ".synode" / "session.toml");
    session << "core_endpoint = \"quic://core.softai.internal:4433\"\n";
    session << "mesh = \"peer\"\n";
  }
  const std::string recorded = render_status(workspace);
  if (recorded.find("session: recorded") == std::string::npos ||
      recorded.find("transport: not connected") == std::string::npos ||
      recorded.find("handshake:") != std::string::npos) {
    return fail("status did not keep a recorded session apart from a handshake\n" + recorded);
  }
  {
    std::ofstream session(workspace / ".synode" / "session.toml");
    session << "core_endpoint = \"quic://127.0.0.1:9\"\n";
    session << "mesh = \"peer\"\n";
    session << "transport = \"udp-quic\"\n";
    session << "rtt_ms = \"1\"\n";
  }
  const std::string udp = render_status(workspace);
  if (udp.find("transport: udp-quic") == std::string::npos || udp.find("handshake: udp") == std::string::npos ||
      udp.find("handshake: simulated") != std::string::npos) {
    return fail("status did not distinguish the udp handshake\n" + udp);
  }
  try {
    up->run({"--core-endpoint", "http://core.softai.internal", "--mesh", "peer", "--workspace",
             workspace.string()});
    return fail("non-quic endpoint was accepted");
  } catch (const std::runtime_error&) {
  }

  std::filesystem::remove_all(workspace / ".synode");
  const std::string idle = render_status(workspace);
  if (idle.find("session: not started") == std::string::npos ||
      idle.find("daemon: not running") == std::string::npos) {
    return fail("status without a session claimed more than it knows\n" + idle);
  }

  std::filesystem::remove_all(workspace);
  return 0;
}
