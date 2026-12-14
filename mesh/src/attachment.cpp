#include "pl/softai/synode/mesh/attachment.hpp"

namespace pl::softai::synode::mesh {
namespace {

class PeerMesh final : public MeshAttachment {
 public:
  const char* name() const override { return "peer"; }
};

class IdleMesh final : public MeshAttachment {
 public:
  const char* name() const override { return "idle"; }
};

}  // namespace

std::unique_ptr<MeshAttachment> create_peer_mesh() { return std::make_unique<PeerMesh>(); }
std::unique_ptr<MeshAttachment> create_idle_mesh() { return std::make_unique<IdleMesh>(); }

LocalPeer::LocalPeer(std::string name) : name_(std::move(name)) {}

pl::softai::synode::protocol::Frame LocalPeer::on_frame(
    const pl::softai::synode::protocol::Frame& inbound) const {
  return inbound;
}

pl::softai::synode::protocol::Frame DirectExchange::send(
    const LocalPeer& from, const LocalPeer& to, const pl::softai::synode::protocol::Frame& frame) const {
  (void)from;
  return to.on_frame(frame);
}

}  // namespace pl::softai::synode::mesh
