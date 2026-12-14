#include "pl/softai/synode/protocol/opcode.hpp"

#include "opcode_factories.hpp"

#include <stdexcept>
#include <string>

namespace pl::softai::synode::protocol {

void OpcodeCatalog::add(std::unique_ptr<OpcodeHandler> handler) {
  if (!handler) {
    throw std::runtime_error("opcode handler is empty");
  }
  if (find(handler->code()) != nullptr) {
    throw std::runtime_error("opcode is already registered");
  }
  handlers_.push_back(std::move(handler));
}

const OpcodeHandler* OpcodeCatalog::find(std::uint16_t code) const {
  for (const auto& handler : handlers_) {
    if (handler->code() == code) {
      return handler.get();
    }
  }
  return nullptr;
}

const OpcodeHandler* OpcodeCatalog::find_by_name(const char* name) const {
  if (name == nullptr) {
    return nullptr;
  }
  for (const auto& handler : handlers_) {
    if (std::string(handler->name()) == name) {
      return handler.get();
    }
  }
  return nullptr;
}

void register_standard_opcodes(OpcodeCatalog& catalog) {
  catalog.add(create_intent_distill());
  catalog.add(create_speculative_tree());
  catalog.add(create_status_query());
}

}  // namespace pl::softai::synode::protocol
