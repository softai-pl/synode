#include "pl/softai/synode/core/local_step.hpp"
#include "pl/softai/synode/core/tree_draft.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

}  // namespace

int main() {
  using pl::softai::synode::core::DraftStep;
  using pl::softai::synode::core::FixedBranchDraft;
  using pl::softai::synode::core::RecordedStep;
  using pl::softai::synode::core::DecodeStep;
  using pl::softai::synode::core::leaf_entropy;
  using pl::softai::synode::core::open_step_source;

  const auto recorded = RecordedStep(DecodeStep{11, 0.10}).current();
  if (recorded.token != 11 || recorded.entropy != 0.10) {
    return fail("recorded step did not keep token and entropy");
  }

  const auto drafted = DraftStep(3, 4, 2).current();
  if (drafted.token != 3) {
    return fail("draft step lost the root token");
  }
  const auto tree = FixedBranchDraft(2).draft(3, 4);
  if (std::fabs(drafted.entropy - leaf_entropy(tree)) > 1e-9) {
    return fail("draft step entropy did not match the speculative leaves");
  }
  if (!(drafted.entropy > 0.42)) {
    return fail("a full local draft stayed below the enterprise threshold");
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-local-step";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace / ".synode");
  {
    const auto source = open_step_source(workspace, 4);
    const auto step = source->current();
    if (step.token != 1 || !(step.entropy > 0.42)) {
      return fail("missing step.toml did not draft from the local root token");
    }
  }
  {
    std::ofstream out(workspace / ".synode" / "step.toml");
    out << "token = 11\n";
    out << "entropy = 0.10\n";
  }
  {
    const auto source = open_step_source(workspace, 4);
    const auto step = source->current();
    if (step.token != 11 || step.entropy != 0.10) {
      return fail("step.toml was not used as the current local step");
    }
  }
  pl::softai::synode::core::write_step(workspace, DecodeStep{4, 0.25});
  {
    const auto source = open_step_source(workspace, 4);
    const auto step = source->current();
    if (step.token != 4 || step.entropy != 0.25) {
      return fail("write_step did not persist the local decode step");
    }
  }
  std::filesystem::remove_all(workspace);
  return EXIT_SUCCESS;
}
