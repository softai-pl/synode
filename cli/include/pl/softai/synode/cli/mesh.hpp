#pragma once

#include "pl/softai/synode/mesh/attachment.hpp"

#include <memory>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

using MeshAttachment = pl::softai::synode::mesh::MeshAttachment;

// Names only. Peer discovery lives in mesh/.
class MeshCatalog {
 public:
  using Factory = std::unique_ptr<MeshAttachment> (*)();

  void add(Factory factory);
  std::unique_ptr<MeshAttachment> create(const std::string& name) const;
  std::string names() const;

 private:
  std::vector<Factory> factories_;
};

void register_mesh_strategies(MeshCatalog& catalog);

}  // namespace pl::softai::synode::cli
