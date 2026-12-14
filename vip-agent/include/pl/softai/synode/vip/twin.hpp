#pragma once

#include "pl/softai/synode/protocol/frame.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"

#include <filesystem>
#include <string>

namespace pl::softai::synode::vip {

// Local twin. distill() must not copy the storage path into the frame.
class UserTwin {
 public:
  void write_local(const std::filesystem::path& workspace, const std::string& raw);
  std::string read_local(const std::filesystem::path& workspace) const;
  pl::softai::synode::protocol::Frame distill(const pl::softai::synode::protocol::OpcodeCatalog& opcodes) const;

 private:
  std::filesystem::path stored_at_;
  std::string raw_;
};

}  // namespace pl::softai::synode::vip
