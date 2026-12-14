#pragma once

#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <cstdint>
#include <filesystem>
#include <string>

namespace pl::softai::synode::vip {

// Writes the graph on disk. publish() carries a count, not the note and not the path.
class IdleGraph {
 public:
  void note(const std::filesystem::path& workspace, const std::string& text);
  pl::softai::synode::protocol::Frame publish(const pl::softai::synode::protocol::OpcodeCatalog& opcodes) const;

 private:
  std::uint32_t updates_{0};
  std::uint32_t stored_bytes_{0};
};

}  // namespace pl::softai::synode::vip
