#include "pl/softai/synode/core/early_exit.hpp"
#include "pl/softai/synode/core/tree_draft.hpp"
#include "pl/softai/synode/vip/scheduler.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

}  // namespace

int main() {
  using pl::softai::synode::core::EarlyExit;
  using pl::softai::synode::core::FixedBranchDraft;
  using pl::softai::synode::vip::RttScheduler;

  const RttScheduler scheduler;
  const auto fast = scheduler.plan(std::chrono::milliseconds{10}, std::chrono::milliseconds{5});
  const auto slow = scheduler.plan(std::chrono::milliseconds{40}, std::chrono::milliseconds{25});
  if (fast.tree_depth == slow.tree_depth || !(fast.entropy_threshold < slow.entropy_threshold)) {
    return fail("two rtt values produced the same plan: depth " + std::to_string(fast.tree_depth) + " / " +
                std::to_string(slow.tree_depth));
  }
  if (fast.tree_depth != 2 || slow.tree_depth != 5) {
    return fail("measured depths " + std::to_string(fast.tree_depth) + " and " + std::to_string(slow.tree_depth));
  }

  const EarlyExit exit(slow.entropy_threshold);
  const FixedBranchDraft draft(2);
  const auto decision = exit.decide(slow.entropy_threshold, 1, {});
  const auto tree = draft.draft(1, slow.tree_depth);
  if (decision == nullptr || tree.token_id() != 1) {
    return fail("strategies rejected the scheduler numbers");
  }
  return EXIT_SUCCESS;
}
