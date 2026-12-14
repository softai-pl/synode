#include "opcode_factories.hpp"

namespace pl::softai::synode::protocol {
namespace {

class StatusQueryHandler final : public OpcodeHandler {
 public:
  std::uint16_t code() const override { return 3; }
  const char* name() const override { return "status_query"; }
};

}  // namespace

std::unique_ptr<OpcodeHandler> create_status_query() {
  return std::make_unique<StatusQueryHandler>();
}

}  // namespace pl::softai::synode::protocol
