#pragma once

#include "pl/softai/synode/protocol/transport.hpp"

#include <filesystem>
#include <memory>

namespace pl::softai::synode::cli {

// Factory Method: a live loopback daemon selects UDP; otherwise simulated-quic.
std::unique_ptr<pl::softai::synode::protocol::Transport> open_session_transport(
    const std::filesystem::path& workspace);

}  // namespace pl::softai::synode::cli
