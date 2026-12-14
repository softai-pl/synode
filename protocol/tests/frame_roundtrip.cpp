#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <cstdint>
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
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::FrameCodec;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;

  FrameCodec codec;
  Frame frame;
  frame.opcode = 2;
  frame.payload = {0x10, 0x20, 0x30};

  const auto bytes = codec.encode(frame);
  const Frame decoded = codec.decode(bytes.data(), bytes.size());
  if (decoded.version != frame.version || decoded.opcode != frame.opcode ||
      decoded.payload != frame.payload) {
    return fail("roundtrip changed the frame");
  }

  Frame empty;
  empty.opcode = 3;
  const auto empty_bytes = codec.encode(empty);
  const Frame decoded_empty = codec.decode(empty_bytes.data(), empty_bytes.size());
  if (!decoded_empty.payload.empty() || decoded_empty.opcode != 3) {
    return fail("empty payload did not roundtrip");
  }

  auto bad_magic = bytes;
  bad_magic[0] = static_cast<std::uint8_t>(bad_magic[0] ^ 0xffu);
  try {
    codec.decode(bad_magic.data(), bad_magic.size());
    return fail("bad magic was accepted");
  } catch (const std::runtime_error&) {
  }

  try {
    codec.decode(bytes.data(), 4);
    return fail("short buffer was accepted");
  } catch (const std::runtime_error&) {
  }

  OpcodeCatalog catalog;
  register_standard_opcodes(catalog);
  const auto* tree = catalog.find(2);
  const auto* missing = catalog.find(99);
  if (tree == nullptr || std::string(tree->name()) != "speculative_tree" || missing != nullptr) {
    return fail("opcode catalog did not resolve the registered handlers");
  }
  if (catalog.find(1) == nullptr || std::string(catalog.find(1)->name()) != "intent_distill" ||
      catalog.find(3) == nullptr || std::string(catalog.find(3)->name()) != "status_query") {
    return fail("standard opcodes are missing");
  }

  return EXIT_SUCCESS;
}
