#include "pl/softai/synode/protocol/flat_frame.hpp"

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
  using pl::softai::synode::protocol::FlatFrameCodec;
  using pl::softai::synode::protocol::Frame;

  FlatFrameCodec codec;
  Frame frame;
  frame.opcode = 2;
  frame.payload = {0x10, 0x20, 0x30};
  const auto bytes = codec.encode(frame);
  const Frame decoded = codec.decode(bytes.data(), bytes.size());
  if (decoded.version != frame.version || decoded.opcode != frame.opcode || decoded.payload != frame.payload) {
    return fail("flatbuffers roundtrip changed the frame");
  }

  Frame empty;
  empty.opcode = 3;
  const auto empty_bytes = codec.encode(empty);
  const Frame decoded_empty = codec.decode(empty_bytes.data(), empty_bytes.size());
  if (!decoded_empty.payload.empty() || decoded_empty.opcode != 3) {
    return fail("empty flatbuffers payload did not roundtrip");
  }

  try {
    codec.decode(bytes.data(), 2);
    return fail("truncated flatbuffers frame was accepted");
  } catch (const std::runtime_error&) {
  }
  return EXIT_SUCCESS;
}
