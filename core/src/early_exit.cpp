#include "pl/softai/synode/core/early_exit.hpp"

namespace pl::softai::synode::core {

LocalToken::LocalToken(std::uint32_t token) : token_(token) {}
const char* LocalToken::name() const { return "local"; }

RemoteFrame::RemoteFrame(pl::softai::synode::protocol::Frame frame) : frame_(std::move(frame)) {}
const char* RemoteFrame::name() const { return "remote"; }

EarlyExit::EarlyExit(double threshold) : threshold_(threshold) {}

std::unique_ptr<ExitDecision> EarlyExit::decide(double entropy, std::uint32_t token,
                                                const pl::softai::synode::protocol::Frame& remote) const {
  if (entropy < threshold_) {
    return std::make_unique<LocalToken>(token);
  }
  return std::make_unique<RemoteFrame>(remote);
}

}  // namespace pl::softai::synode::core
