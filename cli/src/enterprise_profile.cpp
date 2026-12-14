#include "pl/softai/synode/cli/profile.hpp"

#include <string>

namespace pl::softai::synode::cli {
namespace {

class EnterpriseProfile final : public NodeProfile {
 public:
  const char* name() const override { return "enterprise"; }
  void use_device(const std::string& device) override { device_ = device; }
  std::string toml() const override {
    return std::string("[node]\n") + "id = \"node-workstation-01\"\n" + "profile = \"enterprise\"\n" +
           "mode = \"vip-hybrid\"\n" + "\n" + "[compute.local]\n" + "device = \"" + device_ + "\"\n" +
           "max_vram_fraction = 0.75\n" + "quantization = \"fp8\"\n" + "early_exit_entropy_threshold = 0.42\n" +
           "speculative_tree_depth = 5\n" + "\n" + "[network.transport]\n" + "protocol = \"quic\"\n" +
           "target_mtu = 1350\n" + "adaptive_latency_routing = true\n";
  }

 private:
  std::string device_{"cpu"};
};

std::unique_ptr<NodeProfile> make_enterprise() { return std::make_unique<EnterpriseProfile>(); }

}  // namespace

void ProfileCatalog::add(Factory factory) { factories_.push_back(factory); }

std::unique_ptr<NodeProfile> ProfileCatalog::create(const std::string& name) const {
  for (const Factory factory : factories_) {
    auto profile = factory();
    if (profile && profile->name() == name) {
      return profile;
    }
  }
  return nullptr;
}

std::string ProfileCatalog::names() const {
  std::string out;
  for (const Factory factory : factories_) {
    const auto profile = factory();
    if (!out.empty()) {
      out += ", ";
    }
    out += profile->name();
  }
  return out;
}

void register_profiles(ProfileCatalog& catalog) { catalog.add(make_enterprise); }

}  // namespace pl::softai::synode::cli
