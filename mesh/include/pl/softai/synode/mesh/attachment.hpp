#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <memory>
#include <string>

namespace pl::softai::synode::mesh {

class MeshAttachment {
 public:
  virtual ~MeshAttachment() = default;
  virtual const char* name() const = 0;
};

std::unique_ptr<MeshAttachment> create_peer_mesh();
std::unique_ptr<MeshAttachment> create_idle_mesh();

class LocalPeer {
 public:
  explicit LocalPeer(std::string name);
  const std::string& name() const { return name_; }
  pl::softai::synode::protocol::Frame on_frame(const pl::softai::synode::protocol::Frame& inbound) const;

 private:
  std::string name_;
};

// Two peers only. No third process and no central orchestrator.
class DirectExchange {
 public:
  pl::softai::synode::protocol::Frame send(const LocalPeer& from, const LocalPeer& to,
                                           const pl::softai::synode::protocol::Frame& frame) const;
};

}  // namespace pl::softai::synode::mesh
