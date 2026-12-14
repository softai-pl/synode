#include "pl/softai/synode/connectors/adapter.hpp"
#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

}  // namespace

int main() {
  using pl::softai::synode::connectors::AdapterCatalog;
  using pl::softai::synode::connectors::register_adapters;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  AdapterCatalog adapters;
  register_adapters(adapters);
  if (adapters.create("google") == nullptr || adapters.create("anthropic") == nullptr ||
      adapters.create("vllm") == nullptr) {
    return fail("provider types are not registered");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  Frame request;
  request.opcode = opcodes.find_by_name("speculative_tree")->code();
  request.payload = {1, 2, 3};
  const auto loopback = adapters.create("loopback");
  const Frame reply = loopback->respond(request);
  if (reply.opcode != request.opcode || reply.payload != request.payload) {
    return fail("loopback adapter changed the speculative_tree frame");
  }
  return EXIT_SUCCESS;
}
