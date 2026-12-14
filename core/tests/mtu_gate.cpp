#include "pl/softai/synode/core/profile_numbers.hpp"
#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/mtu_gate.hpp"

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
  using pl::softai::synode::core::ProfileNumbers;
  using pl::softai::synode::protocol::Frame;
  using pl::softai::synode::protocol::FrameCodec;
  using pl::softai::synode::protocol::MtuGate;
  using pl::softai::synode::protocol::kHeaderBytes;

  const std::string profile = "target_mtu = 1350\n";
  const std::size_t mtu = ProfileNumbers::target_mtu(profile);
  const MtuGate gate(mtu);
  const FrameCodec codec;

  Frame fits;
  fits.payload.assign(mtu - kHeaderBytes, 1);
  gate.accept(fits);
  const auto encoded = codec.encode(fits);
  if (encoded.size() != mtu) {
    return fail("codec and gate disagree on a frame that fits");
  }

  Frame oversized;
  oversized.payload.assign(mtu - kHeaderBytes + 1, 2);
  const auto still_encoded = codec.encode(oversized);
  if (still_encoded.size() != mtu + 1) {
    return fail("codec refused a frame; the mtu check belongs on the gate");
  }
  try {
    gate.accept(oversized);
    return fail("gate accepted a frame past the profile mtu");
  } catch (const std::runtime_error&) {
  }
  return EXIT_SUCCESS;
}
