#include "pl/softai/synode/mesh/attachment.hpp"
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
  using pl::softai::synode::mesh::DirectExchange;
  using pl::softai::synode::mesh::LocalPeer;
  using pl::softai::synode::mesh::create_idle_mesh;
  using pl::softai::synode::mesh::create_peer_mesh;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  const auto peer = create_peer_mesh();
  const auto idle = create_idle_mesh();
  if (peer == nullptr || idle == nullptr || std::string(peer->name()) != "peer" ||
      std::string(idle->name()) != "idle") {
    return fail("mesh strategies are missing");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* query = opcodes.find_by_name("status_query");
  Frame request;
  request.opcode = query->code();
  request.payload = {4, 5};

  const LocalPeer left("left");
  const LocalPeer right("right");
  const Frame reply = DirectExchange{}.send(left, right, request);
  if (reply.opcode != request.opcode || reply.payload != request.payload) {
    return fail("two peers did not exchange status_query");
  }
  return EXIT_SUCCESS;
}
