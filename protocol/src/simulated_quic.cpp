#include "pl/softai/synode/protocol/transport.hpp"

namespace pl::softai::synode::protocol {
namespace {

class SimulatedQuicTransport final : public Transport {
 public:
  explicit SimulatedQuicTransport(std::chrono::milliseconds one_way) : one_way_(one_way) {}

  const char* name() const override { return "simulated-quic"; }

  Frame exchange(const Frame& request) override { return request; }

  std::chrono::milliseconds rtt() const override { return one_way_ + one_way_; }

 private:
  std::chrono::milliseconds one_way_;
};

}  // namespace

std::unique_ptr<Transport> create_simulated_quic(std::chrono::milliseconds one_way) {
  return std::make_unique<SimulatedQuicTransport>(one_way);
}

}  // namespace pl::softai::synode::protocol
