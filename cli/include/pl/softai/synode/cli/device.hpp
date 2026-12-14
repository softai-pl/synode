#pragma once

#include <memory>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

// Chain of responsibility. InitCommand asks the catalog; it does not branch on a vendor.
class ComputeDevice {
 public:
  virtual ~ComputeDevice() = default;
  virtual const char* name() const = 0;
  virtual bool present() const = 0;
};

class DeviceCatalog {
 public:
  using Factory = std::unique_ptr<ComputeDevice> (*)();

  void add(Factory factory);
  std::unique_ptr<ComputeDevice> select() const;

 private:
  std::vector<Factory> factories_;
};

void register_devices(DeviceCatalog& catalog);

}  // namespace pl::softai::synode::cli
