#pragma once

#include "pl/softai/synode/mesh/attachment.hpp"

#include <cstdint>
#include <vector>

namespace pl::softai::synode::mesh {

// Stand-in mask around a frame. This is not a production cipher.
class FrameSeal {
 public:
  virtual ~FrameSeal() = default;
  virtual pl::softai::synode::protocol::Frame close(const pl::softai::synode::protocol::Frame& plain) const = 0;
  virtual pl::softai::synode::protocol::Frame open(const pl::softai::synode::protocol::Frame& closed) const = 0;
};

class MaskSeal final : public FrameSeal {
 public:
  pl::softai::synode::protocol::Frame close(const pl::softai::synode::protocol::Frame& plain) const override;
  pl::softai::synode::protocol::Frame open(const pl::softai::synode::protocol::Frame& closed) const override;
};

// Strategy: AES-256-GCM seal. The key is supplied by the caller; this type does not invent one.
class AesGcmSeal final : public FrameSeal {
 public:
  explicit AesGcmSeal(std::vector<std::uint8_t> key);
  pl::softai::synode::protocol::Frame close(const pl::softai::synode::protocol::Frame& plain) const override;
  pl::softai::synode::protocol::Frame open(const pl::softai::synode::protocol::Frame& closed) const override;

 private:
  std::vector<std::uint8_t> key_;
};

class PayloadRule {
 public:
  virtual ~PayloadRule() = default;
  virtual void admit(const pl::softai::synode::protocol::Frame& frame) const = 0;
};

class RejectLocalPath final : public PayloadRule {
 public:
  void admit(const pl::softai::synode::protocol::Frame& frame) const override;
};

// Policy then seal, then the existing direct exchange. DirectExchange has no mode flag.
class SealedExchange {
 public:
  SealedExchange(const FrameSeal& seal, const PayloadRule& rule, const DirectExchange& direct);
  pl::softai::synode::protocol::Frame send(const LocalPeer& from, const LocalPeer& to,
                                           const pl::softai::synode::protocol::Frame& frame) const;

 private:
  const FrameSeal& seal_;
  const PayloadRule& rule_;
  const DirectExchange& direct_;
};

}  // namespace pl::softai::synode::mesh
