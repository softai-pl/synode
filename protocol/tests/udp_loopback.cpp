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
  using pl::softai::synode::protocol::create_udp_quic;
  using pl::softai::synode::protocol::register_standard_opcodes;

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* query = opcodes.find_by_name("status_query");
  if (query == nullptr) {
    return fail("status_query opcode is missing");
  }

  Frame request;
  request.opcode = query->code();
  request.payload = {9, 8, 7, 6};

  const auto udp = create_udp_quic();
  if (std::string(udp->name()) != "udp-quic") {
    return fail("udp transport has the wrong name");
  }
  const Frame reply = udp->exchange(request);
  if (reply.opcode != request.opcode || reply.payload != request.payload) {
    return fail("udp loopback did not return the same bytes");
  }

  const auto simulated = create_simulated_quic(std::chrono::milliseconds{15});
  const Frame echo = simulated->exchange(request);
  if (std::string(simulated->name()) != "simulated-quic" || echo.payload != request.payload ||
      simulated->rtt().count() != 30) {
    return fail("simulated-quic changed when udp was added");
  }
  return EXIT_SUCCESS;
}
