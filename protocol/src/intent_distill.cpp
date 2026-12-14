#include "opcode_factories.hpp"

namespace pl::softai::synode::protocol {
namespace {

class IntentDistillHandler final : public OpcodeHandler {
 public:
  std::uint16_t code() const override { return 1; }
  const char* name() const override { return "intent_distill"; }
};

}  // namespace

std::unique_ptr<OpcodeHandler> create_intent_distill() {
  return std::make_unique<IntentDistillHandler>();
}

}  // namespace pl::softai::synode::protocol
