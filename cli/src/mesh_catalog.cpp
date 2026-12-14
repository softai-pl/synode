#include "pl/softai/synode/cli/mesh.hpp"

namespace pl::softai::synode::cli {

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
  catalog.add(pl::softai::synode::mesh::create_peer_mesh);
  catalog.add(pl::softai::synode::mesh::create_idle_mesh);
}

}  // namespace pl::softai::synode::cli
