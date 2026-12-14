#include "pl/softai/synode/connectors/adapter.hpp"

namespace pl::softai::synode::connectors {
namespace {

class LoopbackAdapter final : public FrameAdapter {
 public:
  const char* name() const override { return "loopback"; }
  pl::softai::synode::protocol::Frame respond(
      const pl::softai::synode::protocol::Frame& request) const override {
    return request;
  }
};

class UnlinkedProvider : public FrameAdapter {
 public:
  explicit UnlinkedProvider(const char* name) : name_(name) {}
  const char* name() const override { return name_; }
  pl::softai::synode::protocol::Frame respond(
      const pl::softai::synode::protocol::Frame&) const override {
    throw std::runtime_error(std::string(name_) + " sdk is not linked");
  }

 private:
  const char* name_;
};

class GoogleAdapter final : public UnlinkedProvider {
 public:
  GoogleAdapter() : UnlinkedProvider("google") {}
};

class AnthropicAdapter final : public UnlinkedProvider {
 public:
  AnthropicAdapter() : UnlinkedProvider("anthropic") {}
};

class VllmAdapter final : public UnlinkedProvider {
 public:
  VllmAdapter() : UnlinkedProvider("vllm") {}
};

std::unique_ptr<FrameAdapter> make_loopback() { return std::make_unique<LoopbackAdapter>(); }
std::unique_ptr<FrameAdapter> make_google() { return std::make_unique<GoogleAdapter>(); }
std::unique_ptr<FrameAdapter> make_anthropic() { return std::make_unique<AnthropicAdapter>(); }
std::unique_ptr<FrameAdapter> make_vllm() { return std::make_unique<VllmAdapter>(); }

}  // namespace

void AdapterCatalog::add(Factory factory) { factories_.push_back(factory); }

std::unique_ptr<FrameAdapter> AdapterCatalog::create(const std::string& name) const {
  for (const Factory factory : factories_) {
    auto adapter = factory();
    if (adapter && adapter->name() == name) {
      return adapter;
    }
  }
  return nullptr;
}

std::string AdapterCatalog::names() const {
  std::string out;
  for (const Factory factory : factories_) {
    if (!out.empty()) {
      out += ", ";
    }
    out += factory()->name();
  }
  return out;
}

void register_adapters(AdapterCatalog& catalog) {
  catalog.add(make_loopback);
  catalog.add(make_google);
  catalog.add(make_anthropic);
  catalog.add(make_vllm);
}

}  // namespace pl::softai::synode::connectors
