#include "pl/softai/synode/vip/twin.hpp"

#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace pl::softai::synode::vip {

std::vector<std::uint8_t> encode_intent_tokens(const std::string& raw) {
  std::vector<std::uint8_t> out;
  out.reserve(raw.size() * 4);
  for (const unsigned char byte : raw) {
    out.push_back(byte);
    out.push_back(0);
    out.push_back(0);
    out.push_back(0);
  }
  return out;
}

void UserTwin::write_local(const std::filesystem::path& workspace, const std::string& raw) {
  const auto dir = workspace / "vip-agent";
  std::filesystem::create_directories(dir);
  stored_at_ = dir / "context.txt";
  std::ofstream out(stored_at_);
  if (!out) {
    throw std::runtime_error("cannot write twin");
  }
  out << raw;
  raw_ = raw;
}

std::string UserTwin::read_local(const std::filesystem::path& workspace) const {
  std::ifstream in(workspace / "vip-agent" / "context.txt");
  if (!in) {
    throw std::runtime_error("twin is missing");
  }
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

pl::softai::synode::protocol::Frame UserTwin::distill(
    const pl::softai::synode::protocol::OpcodeCatalog& opcodes) const {
  const auto* intent = opcodes.find_by_name("intent_distill");
  if (intent == nullptr) {
    throw std::runtime_error("intent_distill opcode is missing");
  }
  pl::softai::synode::protocol::Frame frame;
  frame.opcode = intent->code();
  frame.payload = encode_intent_tokens(raw_);
  return frame;
}

}  // namespace pl::softai::synode::vip
