#pragma once

#include "pl/softai/synode/core/speculative_node.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace pl::softai::synode::core {

struct DecodeStep {
  std::uint32_t token{1};
  double entropy{0.0};
};

// Strategy (GoF): the current local decode step supplies token and entropy.
class StepSource {
 public:
  virtual ~StepSource() = default;
  virtual DecodeStep current() const = 0;
};

class RecordedStep final : public StepSource {
 public:
  explicit RecordedStep(DecodeStep step);
  DecodeStep current() const override;

 private:
  DecodeStep step_;
};

class DraftStep final : public StepSource {
 public:
  DraftStep(std::uint32_t token, std::uint32_t depth, std::uint32_t branch_factor);
  DecodeStep current() const override;

 private:
  std::uint32_t token_;
  std::uint32_t depth_;
  std::uint32_t branch_factor_;
};

double leaf_entropy(const SpeculativeNode& tree);

// Factory Method: recorded step.toml when entropy is present, otherwise a local draft.
std::unique_ptr<StepSource> open_step_source(const std::filesystem::path& workspace, std::uint32_t depth);
void write_step(const std::filesystem::path& workspace, const DecodeStep& step);

}  // namespace pl::softai::synode::core
