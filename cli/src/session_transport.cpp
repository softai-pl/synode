#include "session_transport.hpp"

#include "daemon_record.hpp"

#include <chrono>
#include <stdexcept>
#include <string>

namespace pl::softai::synode::cli {

std::unique_ptr<pl::softai::synode::protocol::Transport> open_session_transport(
    const std::filesystem::path& workspace) {
  if (!daemon_running(workspace)) {
    return pl::softai::synode::protocol::create_simulated_quic(std::chrono::milliseconds{0});
  }
  const auto record = read_daemon_record(workspace);
  const auto split = record->listen.rfind(':');
  if (split == std::string::npos) {
    throw std::runtime_error("daemon listen must be host:port");
  }
  return pl::softai::synode::protocol::create_udp_quic_peer(record->listen.substr(0, split),
                                                           std::stoi(record->listen.substr(split + 1)));
}

}  // namespace pl::softai::synode::cli
