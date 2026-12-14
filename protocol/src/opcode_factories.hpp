#pragma once

#include "pl/softai/synode/protocol/opcode.hpp"

#include <memory>

namespace pl::softai::synode::protocol {

std::unique_ptr<OpcodeHandler> create_intent_distill();
std::unique_ptr<OpcodeHandler> create_speculative_tree();
std::unique_ptr<OpcodeHandler> create_status_query();

}  // namespace pl::softai::synode::protocol
