#pragma once

#include "pl/softai/synode/core/early_exit.hpp"

#include <string>

namespace pl::softai::synode::cli {

struct ExitRecord {
  std::string exit;
  std::string connector;
  std::string connector_opcode;
  std::string connector_payload_bytes;
};

// Visitor (GoF): local stay records the exit; remote dispatch calls one catalog adapter.
ExitRecord record_exit(const pl::softai::synode::core::ExitDecision& decision,
                       const std::string& connector_name);

std::string connector_of(const std::string& requested);

}  // namespace pl::softai::synode::cli
