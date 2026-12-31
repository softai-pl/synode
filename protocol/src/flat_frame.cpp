#include "pl/softai/synode/protocol/flat_frame.hpp"

#include "synaptic_generated.h"

#include <stdexcept>

namespace pl::softai::synode::protocol {

std::vector<std::uint8_t> FlatFrameCodec::encode(const Frame& frame) const {
  flatbuffers::FlatBufferBuilder builder;
  const auto payload = builder.CreateVector(frame.payload);
  const auto root = CreateFrame(builder, frame.version, static_cast<Opcode>(frame.opcode), payload);
  FinishFrameBuffer(builder, root);
  return {builder.GetBufferPointer(), builder.GetBufferPointer() + builder.GetSize()};
}

Frame FlatFrameCodec::decode(const std::uint8_t* data, std::size_t size) const {
  if (data == nullptr || size == 0) {
    throw std::runtime_error("flatbuffers frame is empty");
  }
  flatbuffers::Verifier verifier(data, size);
  if (!VerifyFrameBuffer(verifier)) {
    throw std::runtime_error("flatbuffers frame failed verification");
  }
  const auto* root = GetFrame(data);
  Frame frame;
  frame.version = root->version();
  frame.opcode = static_cast<std::uint16_t>(root->opcode());
  if (root->payload() != nullptr) {
    frame.payload.assign(root->payload()->begin(), root->payload()->end());
  }
  return frame;
}

}  // namespace pl::softai::synode::protocol
