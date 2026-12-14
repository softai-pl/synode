#include "pl/softai/synode/cli/mesh.hpp"

namespace pl::softai::synode::cli {
namespace {

class PeerMesh final : public MeshAttachment {
 public:
  const char* name() const override { return "peer"; }
};

class IdleMesh final : public MeshAttachment {
 public:
  const char* name() const override { return "idle"; }
};

std::unique_ptr<MeshAttachment> make_peer() { return std::make_unique<PeerMesh>(); }
std::unique_ptr<MeshAttachment> make_idle() { return std::make_unique<IdleMesh>(); }

}  // namespace

void MeshCatalog::add(Factory factory) { factories_.push_back(factory); }

std::unique_ptr<MeshAttachment> MeshCatalog::create(const std::string& name) const {
  for (const Factory factory : factories_) {
    auto mesh = factory();
    if (mesh && mesh->name() == name) {
      return mesh;
    }
  }
  return nullptr;
}

std::string MeshCatalog::names() const {
  std::string out;
  for (const Factory factory : factories_) {
    const auto mesh = factory();
    if (!out.empty()) {
      out += ", ";
    }
    out += mesh->name();
  }
  return out;
}

void register_mesh_strategies(MeshCatalog& catalog) {
  catalog.add(make_peer);
  catalog.add(make_idle);
}

}  // namespace pl::softai::synode::cli
