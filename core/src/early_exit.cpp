#include "pl/softai/synode/core/early_exit.hpp"

namespace pl::softai::synode::core {

LocalToken::LocalToken(std::uint32_t token) : token_(token) {}
const char* LocalToken::name() const { return "local"; }
void LocalToken::accept(ExitVisitor& visitor) const { visitor.on_local(*this); }

RemoteFrame::RemoteFrame(pl::softai::synode::protocol::Frame frame) : frame_(std::move(frame)) {}
const char* RemoteFrame::name() const { return "remote"; }
void RemoteFrame::accept(ExitVisitor& visitor) const { visitor.on_remote(*this); }

EarlyExit::EarlyExit(double threshold) : threshold_(threshold) {}

std::unique_ptr<ExitDecision> EarlyExit::decide(double entropy, std::uint32_t token,
                                                const pl::softai::synode::protocol::Frame& remote) const {
  if (entropy < threshold_) {
    return std::make_unique<LocalToken>(token);
  }
  return std::make_unique<RemoteFrame>(remote);
}

}  // namespace pl::softai::synode::core
