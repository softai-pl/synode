#pragma once

#include <memory>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

// Strategy. Peer discovery itself stays out of this type until the mesh module exists.
class MeshAttachment {
 public:
  virtual ~MeshAttachment() = default;
  virtual const char* name() const = 0;
};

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
