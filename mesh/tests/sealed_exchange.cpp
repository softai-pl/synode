#include "pl/softai/synode/mesh/sealed.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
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
  using pl::softai::synode::mesh::MaskSeal;
  using pl::softai::synode::mesh::RejectLocalPath;
  using pl::softai::synode::mesh::SealedExchange;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* query = opcodes.find_by_name("status_query");
  if (query == nullptr) {
    return fail("status_query opcode is missing");
  }

  const MaskSeal seal;
  const RejectLocalPath rule;
  const DirectExchange direct;
  const SealedExchange exchange(seal, rule, direct);
  const LocalPeer left("left");
  const LocalPeer right("right");

  Frame query_frame;
  query_frame.opcode = query->code();
  const Frame query_reply = exchange.send(left, right, query_frame);
  if (query_reply.opcode != query_frame.opcode || !query_reply.payload.empty()) {
    return fail("status_query did not survive the sealed exchange");
  }

  Frame plain;
  plain.opcode = query->code();
  plain.payload = {1, 2, 3, 4, 5, 6};
  const Frame opened = exchange.send(left, right, plain);
  if (opened.payload != plain.payload) {
    return fail("mask seal did not roundtrip");
  }
  const Frame closed = seal.close(plain);
  if (closed.payload == plain.payload) {
    return fail("mask seal left the payload unchanged");
  }

  Frame leaked;
  leaked.opcode = query->code();
  const std::string path = "/tmp/local-file";
  leaked.payload.assign(path.begin(), path.end());
  try {
    exchange.send(left, right, leaked);
    return fail("payload with a local path was sent");
  } catch (const std::runtime_error& error) {
    if (std::string(error.what()).find("local path") == std::string::npos) {
      return fail(error.what());
    }
  }
  return EXIT_SUCCESS;
}
