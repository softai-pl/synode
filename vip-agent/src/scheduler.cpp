#include "pl/softai/synode/vip/scheduler.hpp"

namespace pl::softai::synode::vip {

LatencyPlan RttScheduler::plan(std::chrono::milliseconds rtt, std::chrono::milliseconds jitter) const {
  LatencyPlan plan;
  plan.tree_depth = static_cast<std::uint32_t>(1 + rtt.count() / 10);
  plan.entropy_threshold = static_cast<double>(jitter.count()) / 100.0;
  return plan;
}

}  // namespace pl::softai::synode::vip
