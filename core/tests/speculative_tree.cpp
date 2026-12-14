#include "pl/softai/synode/core/profile_numbers.hpp"
#include "pl/softai/synode/core/tree_codec.hpp"
#include "pl/softai/synode/core/tree_draft.hpp"
#include "pl/softai/synode/core/tree_verifier.hpp"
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
  using pl::softai::synode::core::FixedBranchDraft;
  using pl::softai::synode::core::ProfileNumbers;
  using pl::softai::synode::core::SinglePassVerifier;
  using pl::softai::synode::core::TreeCodec;
  using pl::softai::synode::core::tree_levels;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::create_simulated_quic;
  using pl::softai::synode::protocol::register_standard_opcodes;

  const std::string profile =
      "[compute.local]\n"
      "speculative_tree_depth = 5\n";
  const std::uint32_t depth = ProfileNumbers::tree_depth(profile);
  const FixedBranchDraft draft(2);
  const auto tree = draft.draft(1, depth);
  if (tree_levels(tree) != 5) {
    return fail("draft did not build 5 levels");
  }

  const SinglePassVerifier verifier;
  if (!verifier.verify(tree, depth)) {
    return fail("single pass rejected a tree of the requested depth");
  }

  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto* speculative = opcodes.find_by_name("speculative_tree");
  if (speculative == nullptr) {
    return fail("speculative_tree opcode is missing");
  }

  const TreeCodec codec;
  Frame request;
  request.opcode = speculative->code();
  request.payload = codec.encode(tree);

  const auto one_way = std::chrono::milliseconds(20);
  const auto transport = create_simulated_quic(one_way);
  const Frame reply = transport->exchange(request);
  const auto decoded = codec.decode(reply.payload.data(), reply.payload.size());
  if (reply.opcode != request.opcode || tree_levels(decoded) != 5 || decoded.token_id() != 1) {
    return fail("wan echo did not return the same speculative tree");
  }
  const auto measured_rtt_ms = transport->rtt().count();
  if (measured_rtt_ms != 40) {
    return fail("measured rtt_ms=" + std::to_string(measured_rtt_ms) + " expected 40 for this run");
  }
  return EXIT_SUCCESS;
}
