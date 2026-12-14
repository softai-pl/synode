#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace pl::softai::synode::protocol {

// Strategy: one type per opcode. FrameCodec never switches on the code.
class OpcodeHandler {
 public:
  virtual ~OpcodeHandler() = default;
  virtual std::uint16_t code() const = 0;
  virtual const char* name() const = 0;
};

// Factory registry. New opcodes are added by register_standard_opcodes, not by editing the codec.
class OpcodeCatalog {
 public:
  void add(std::unique_ptr<OpcodeHandler> handler);
  const OpcodeHandler* find(std::uint16_t code) const;
  const OpcodeHandler* find_by_name(const char* name) const;

 private:
  std::vector<std::unique_ptr<OpcodeHandler>> handlers_;
};

void register_standard_opcodes(OpcodeCatalog& catalog);

}  // namespace pl::softai::synode::protocol
