#include "pl/softai/synode/core/profile_numbers.hpp"
#include "pl/softai/synode/core/split_train.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

bool contains(const std::vector<std::uint32_t>& tokens, std::uint32_t token) {
  for (const std::uint32_t item : tokens) {
    if (item == token) {
      return true;
    }
  }
  return false;
}

}  // namespace

int main() {
  using pl::softai::synode::core::EarlyExit;
  using pl::softai::synode::core::LocalHead;
  using pl::softai::synode::core::ProfileNumbers;
  using pl::softai::synode::core::RemotePath;
  using pl::softai::synode::core::Sample;
  using pl::softai::synode::core::SplitAssignment;

  const std::string profile = "early_exit_entropy_threshold = 0.42\n";
  const EarlyExit exit(ProfileNumbers::exit_threshold(profile));
  const Sample samples[] = {
      {1, 0.10},
      {2, 0.20},
      {3, 0.90},
      {4, 0.95},
  };
  LocalHead local;
  RemotePath remote;
  const SplitAssignment assignment;
  for (const Sample& sample : samples) {
    assignment.assign(sample, exit, local, remote);
  }

  const auto local_tokens = local.tokens();
  const auto remote_tokens = remote.tokens();
  if (local_tokens.empty() || remote_tokens.empty()) {
    return fail("one of the heads received no samples");
  }
  for (const std::uint32_t token : local_tokens) {
    if (contains(remote_tokens, token)) {
      return fail("local head and remote path share a sample");
    }
  }
  if (!contains(local_tokens, 1) || !contains(local_tokens, 2) || !contains(remote_tokens, 3) ||
      !contains(remote_tokens, 4)) {
    return fail("samples were not split by the early-exit decision");
  }
  return EXIT_SUCCESS;
}
