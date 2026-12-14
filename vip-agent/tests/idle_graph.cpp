#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/vip/idle_graph.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

int main() {
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;
  using pl::softai::synode::vip::IdleGraph;

  const auto workspace = std::filesystem::temp_directory_path() / "synode-idle-RAWPATH";
  std::filesystem::remove_all(workspace);
  IdleGraph graph;
  graph.note(workspace, "alpha note");
  graph.note(workspace, "beta note");
  const std::string stored = read_file(workspace / "vip-agent" / "graph.txt");
  if (stored.find("alpha note") == std::string::npos || stored.find("beta note") == std::string::npos) {
    return fail("graph file did not keep both notes");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto frame = graph.publish(opcodes);
  const std::string payload(frame.payload.begin(), frame.payload.end());
  if (payload.find("alpha note") != std::string::npos || payload.find("beta note") != std::string::npos ||
      payload.find("RAWPATH") != std::string::npos || payload.find(workspace.string()) != std::string::npos) {
    return fail("intent payload contains the note or the path");
  }
  if (frame.payload.size() != 8) {
    return fail("intent payload is not the update count");
  }
  std::filesystem::remove_all(workspace);
  return EXIT_SUCCESS;
}
