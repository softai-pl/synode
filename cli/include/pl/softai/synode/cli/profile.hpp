#pragma once

#include <memory>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

// Strategy: the profile owns the synode.toml document it writes.
class NodeProfile {
 public:
  virtual ~NodeProfile() = default;
  virtual const char* name() const = 0;
  virtual void use_device(const std::string& device) = 0;
  virtual std::string toml() const = 0;
};

class ProfileCatalog {
 public:
  using Factory = std::unique_ptr<NodeProfile> (*)();

  void add(Factory factory);
  std::unique_ptr<NodeProfile> create(const std::string& name) const;
  std::string names() const;

 private:
  std::vector<Factory> factories_;
};

void register_profiles(ProfileCatalog& catalog);

}  // namespace pl::softai::synode::cli
