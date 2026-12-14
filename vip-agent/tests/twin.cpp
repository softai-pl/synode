#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/vip/twin.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

}  // namespace

int main() {
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;
  using pl::softai::synode::vip::UserTwin;

  const auto workspace = std::filesystem::temp_directory_path() / "synode-twin-RAWPATH";
  std::filesystem::remove_all(workspace);
  UserTwin twin;
  twin.write_local(workspace, "short functions");
  if (twin.read_local(workspace) != "short functions") {
    return fail("twin did not roundtrip on local disk");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto frame = twin.distill(opcodes);
  const std::string payload(frame.payload.begin(), frame.payload.end());
  if (payload.find("RAWPATH") != std::string::npos || payload.find(workspace.string()) != std::string::npos) {
    return fail("intent payload contains the raw file path");
  }
  if (payload != "short functions") {
    return fail("intent payload dropped the distilled note");
  }
  std::filesystem::remove_all(workspace);
  return EXIT_SUCCESS;
}
