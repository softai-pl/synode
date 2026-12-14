#include "pl/softai/synode/core/early_exit.hpp"
#include "pl/softai/synode/core/prefill.hpp"
#include "pl/softai/synode/core/profile_numbers.hpp"
#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

}  // namespace

int main() {
  using pl::softai::synode::core::EarlyExit;
  using pl::softai::synode::core::KvPrefill;
  using pl::softai::synode::core::LocalToken;
  using pl::softai::synode::core::ProfileNumbers;
  using pl::softai::synode::core::RemoteFrame;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  const std::string profile =
      "[compute.local]\n"
      "early_exit_entropy_threshold = 0.42\n";
  const double threshold = ProfileNumbers::exit_threshold(profile);
  if (threshold != 0.42) {
    return fail("profile threshold was not 0.42");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* speculative = opcodes.find_by_name("speculative_tree");
  Frame remote;
  remote.opcode = speculative->code();
  remote.payload = {9, 9, 9};

  const EarlyExit exit(threshold);
  const auto local = exit.decide(0.10, 7, remote);
  const auto sent = exit.decide(0.90, 7, remote);
  const auto* local_token = dynamic_cast<LocalToken*>(local.get());
  const auto* remote_frame = dynamic_cast<RemoteFrame*>(sent.get());
  if (local_token == nullptr || local_token->token() != 7 || std::string(local->name()) != "local") {
    return fail("low entropy did not stay on the node");
  }
  if (remote_frame == nullptr || remote_frame->frame().opcode != remote.opcode ||
      std::string(sent->name()) != "remote") {
    return fail("high entropy did not leave as a frame");
  }

  std::vector<std::uint8_t> document(100, 0xab);
  const auto projected = KvPrefill{}.project(document);
  if (projected.size() >= document.size() || projected == document) {
    return fail("prefill copied the document instead of projecting it");
  }
  return EXIT_SUCCESS;
}
