#pragma once

#include "pl/softai/synode/core/early_exit.hpp"

#include <cstdint>
#include <vector>

namespace pl::softai::synode::core {

struct Sample {
  std::uint32_t token{0};
  double entropy{0};
};

// CPU sketch of a split checkpoint. A CUDA head would be another type.
class ExampleSink {
 public:
  virtual ~ExampleSink() = default;
  virtual void take(const Sample& sample) = 0;
  virtual std::vector<std::uint32_t> tokens() const = 0;
};

class LocalHead final : public ExampleSink {
 public:
  void take(const Sample& sample) override;
  std::vector<std::uint32_t> tokens() const override;

 private:
  std::vector<std::uint32_t> tokens_;
};

class RemotePath final : public ExampleSink {
 public:
  void take(const Sample& sample) override;
  std::vector<std::uint32_t> tokens() const override;

 private:
  std::vector<std::uint32_t> tokens_;
};

class SplitAssignment {
 public:
  void assign(const Sample& sample, const ExitPolicy& exit, ExampleSink& local, ExampleSink& remote) const;
};

}  // namespace pl::softai::synode::core
