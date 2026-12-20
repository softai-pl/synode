#include "pl/softai/synode/core/early_exit.hpp"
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

int main(int argc, char** argv) {
  using pl::softai::synode::core::LocalToken;
  using pl::softai::synode::core::NeuroHead;
  using pl::softai::synode::core::RemoteFrame;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  if (argc < 2) {
    return fail("usage: neuro_head <weights>");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* speculative = opcodes.find_by_name("speculative_tree");
  Frame remote;
  remote.opcode = speculative->code();
  remote.payload = {9, 9, 9};

  const NeuroHead head(argv[1]);
  const auto local = head.decide(0.10, 7, remote);
  const auto sent = head.decide(0.90, 7, remote);
  const auto* local_token = dynamic_cast<LocalToken*>(local.get());
  const auto* remote_frame = dynamic_cast<RemoteFrame*>(sent.get());
  if (local_token == nullptr || local_token->token() != 7 || std::string(local->name()) != "local") {
    return fail("trained head did not keep the low-entropy token on the node");
  }
  if (remote_frame == nullptr || remote_frame->frame().opcode != remote.opcode ||
      std::string(sent->name()) != "remote") {
    return fail("trained head did not send the high-entropy token as a frame");
  }
  return EXIT_SUCCESS;
}
