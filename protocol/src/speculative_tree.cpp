#include "opcode_factories.hpp"

namespace pl::softai::synode::protocol {
namespace {

class SpeculativeTreeHandler final : public OpcodeHandler {
 public:
  std::uint16_t code() const override { return 2; }
  const char* name() const override { return "speculative_tree"; }
};

}  // namespace

std::unique_ptr<OpcodeHandler> create_speculative_tree() {
  return std::make_unique<SpeculativeTreeHandler>();
}

}  // namespace pl::softai::synode::protocol
