#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/protocol/transport.hpp"

#include <chrono>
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
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::create_simulated_quic;
  using pl::softai::synode::protocol::register_standard_opcodes;

  OpcodeCatalog catalog;
  register_standard_opcodes(catalog);
  const auto* query = catalog.find_by_name("status_query");
  if (query == nullptr) {
    return fail("status_query is not registered");
  }

  Frame request;
  request.opcode = query->code();
  request.payload = {1, 2, 3};

  const auto one_way = std::chrono::milliseconds(15);
  const auto transport = create_simulated_quic(one_way);
  const Frame reply = transport->exchange(request);
  if (reply.version != request.version || reply.opcode != request.opcode ||
      reply.payload != request.payload) {
    return fail("simulated quic did not echo the status_query frame");
  }
  if (std::string(transport->name()) != "simulated-quic" || transport->rtt() != one_way + one_way) {
    return fail("simulated quic rtt is not twice the one-way delay");
  }
  return EXIT_SUCCESS;
}
