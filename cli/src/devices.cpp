#include "pl/softai/synode/cli/device.hpp"

#include <filesystem>

namespace pl::softai::synode::cli {
namespace {

class CudaDevice final : public ComputeDevice {
 public:
  const char* name() const override { return "cuda:0"; }
  bool present() const override {
    return std::filesystem::exists("/usr/local/cuda/version.json") ||
           std::filesystem::exists("/usr/bin/nvidia-smi");
  }
};

class MetalDevice final : public ComputeDevice {
 public:
  const char* name() const override { return "metal"; }
  bool present() const override {
    return std::filesystem::exists("/System/Library/Frameworks/Metal.framework");
  }
};

class CpuDevice final : public ComputeDevice {
 public:
  const char* name() const override { return "cpu"; }
  bool present() const override { return true; }
};

std::unique_ptr<ComputeDevice> make_cuda() { return std::make_unique<CudaDevice>(); }
std::unique_ptr<ComputeDevice> make_metal() { return std::make_unique<MetalDevice>(); }
std::unique_ptr<ComputeDevice> make_cpu() { return std::make_unique<CpuDevice>(); }

}  // namespace

void DeviceCatalog::add(Factory factory) { factories_.push_back(factory); }

std::unique_ptr<ComputeDevice> DeviceCatalog::select() const {
  for (const Factory factory : factories_) {
    auto device = factory();
    if (device && device->present()) {
      return device;
    }
  }
  return nullptr;
}

void register_devices(DeviceCatalog& catalog) {
  catalog.add(make_cuda);
  catalog.add(make_metal);
  catalog.add(make_cpu);
}

}  // namespace pl::softai::synode::cli
