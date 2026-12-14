#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <cstdint>
#include <memory>

namespace pl::softai::synode::core {

class LocalToken;
class RemoteFrame;

class ExitVisitor {
 public:
  virtual ~ExitVisitor() = default;
  virtual void on_local(const LocalToken& token) = 0;
  virtual void on_remote(const RemoteFrame& frame) = 0;
};

class ExitDecision {
 public:
  virtual ~ExitDecision() = default;
  virtual const char* name() const = 0;
  virtual void accept(ExitVisitor& visitor) const = 0;
};

class LocalToken final : public ExitDecision {
 public:
  explicit LocalToken(std::uint32_t token);
  const char* name() const override;
  void accept(ExitVisitor& visitor) const override;
  std::uint32_t token() const { return token_; }

 private:
  std::uint32_t token_;
};

class RemoteFrame final : public ExitDecision {
 public:
  explicit RemoteFrame(pl::softai::synode::protocol::Frame frame);
  const char* name() const override;
  void accept(ExitVisitor& visitor) const override;
  const pl::softai::synode::protocol::Frame& frame() const { return frame_; }

 private:
  pl::softai::synode::protocol::Frame frame_;
};

// The entropy comparison lives only here. Threshold is profile data.
class EarlyExit {
 public:
  explicit EarlyExit(double threshold);
  std::unique_ptr<ExitDecision> decide(double entropy, std::uint32_t token,
                                       const pl::softai::synode::protocol::Frame& remote) const;

 private:
  double threshold_;
};

}  // namespace pl::softai::synode::core
