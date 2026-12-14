#include "pl/softai/synode/vip/idle_graph.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace pl::softai::synode::vip {
namespace {

void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
  out.push_back(static_cast<std::uint8_t>(value & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xffu));
  out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xffu));
}

}  // namespace

void IdleGraph::note(const std::filesystem::path& workspace, const std::string& text) {
  const auto dir = workspace / "vip-agent";
  std::filesystem::create_directories(dir);
  std::ofstream out(dir / "graph.txt", std::ios::app);
  if (!out) {
    throw std::runtime_error("cannot write twin graph");
  }
  out << text << '\n';
  updates_ += 1;
  stored_bytes_ += static_cast<std::uint32_t>(text.size());
}

pl::softai::synode::protocol::Frame IdleGraph::publish(
    const pl::softai::synode::protocol::OpcodeCatalog& opcodes) const {
  const auto* intent = opcodes.find_by_name("intent_distill");
  if (intent == nullptr) {
    throw std::runtime_error("intent_distill opcode is missing");
  }
  pl::softai::synode::protocol::Frame frame;
  frame.opcode = intent->code();
  append_u32(frame.payload, updates_);
  append_u32(frame.payload, stored_bytes_);
  return frame;
}

}  // namespace pl::softai::synode::vip
