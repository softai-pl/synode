#pragma once

#include <chrono>
#include <cstdint>

namespace pl::softai::synode::vip {

// Numbers for early-exit and the tree drafter. This type does not open a session file.
struct LatencyPlan {
  double entropy_threshold{0};
  std::uint32_t tree_depth{0};
};

class RttScheduler {
 public:
  LatencyPlan plan(std::chrono::milliseconds rtt, std::chrono::milliseconds jitter) const;
};

}  // namespace pl::softai::synode::vip
