#include "pl/softai/synode/core/early_exit.hpp"

#include <dlfcn.h>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace pl::softai::synode::core {

LocalToken::LocalToken(std::uint32_t token) : token_(token) {}
const char* LocalToken::name() const { return "local"; }
void LocalToken::accept(ExitVisitor& visitor) const { visitor.on_local(*this); }

RemoteFrame::RemoteFrame(pl::softai::synode::protocol::Frame frame) : frame_(std::move(frame)) {}
const char* RemoteFrame::name() const { return "remote"; }
void RemoteFrame::accept(ExitVisitor& visitor) const { visitor.on_remote(*this); }

EarlyExit::EarlyExit(double threshold) : threshold_(threshold) {}

std::unique_ptr<ExitDecision> EarlyExit::decide(double entropy, std::uint32_t token,
                                                const pl::softai::synode::protocol::Frame& remote) const {
  if (entropy < threshold_) {
    return std::make_unique<LocalToken>(token);
  }
  return std::make_unique<RemoteFrame>(remote);
}

namespace {

using LoadFn = void* (*)(const char*);
using DestroyFn = void (*)(void*);
using ForwardFn = int (*)(void*, const float*, std::size_t, float*, std::size_t);

std::vector<std::string> library_candidates() {
  std::vector<std::string> found;
  if (const char* env = std::getenv("NEURO_NETWORK_LIB")) {
    found.emplace_back(env);
  }
  found.emplace_back("../neuro-network/build/libpl_softai_neuro.dylib");
  found.emplace_back("../neuro-network/build/libpl_softai_neuro.so");
  found.emplace_back("../../neuro-network/build/libpl_softai_neuro.dylib");
  found.emplace_back("../../neuro-network/build/libpl_softai_neuro.so");
  return found;
}

void* open_library() {
  for (const std::string& candidate : library_candidates()) {
    if (void* handle = dlopen(candidate.c_str(), RTLD_NOW)) {
      return handle;
    }
  }
  throw std::runtime_error("libpl_softai_neuro not found; build neuro-network or set NEURO_NETWORK_LIB");
}

}  // namespace

struct NeuroHead::Engine {
  void* library{nullptr};
  void* handle{nullptr};
  DestroyFn destroy{nullptr};
  ForwardFn forward{nullptr};

  ~Engine() {
    if (handle != nullptr && destroy != nullptr) {
      destroy(handle);
    }
    if (library != nullptr) {
      dlclose(library);
    }
  }
};

NeuroHead::NeuroHead(const std::string& weights) : engine_(std::make_unique<Engine>()) {
  engine_->library = open_library();
  auto load = reinterpret_cast<LoadFn>(dlsym(engine_->library, "pl_softai_neuro_engine_load"));
  engine_->destroy = reinterpret_cast<DestroyFn>(dlsym(engine_->library, "pl_softai_neuro_engine_destroy"));
  engine_->forward = reinterpret_cast<ForwardFn>(dlsym(engine_->library, "pl_softai_neuro_engine_forward"));
  if (load == nullptr || engine_->destroy == nullptr || engine_->forward == nullptr) {
    throw std::runtime_error("libpl_softai_neuro is missing the engine ABI");
  }
  engine_->handle = load(weights.c_str());
  if (engine_->handle == nullptr) {
    throw std::runtime_error("engine_load failed: " + weights);
  }
}

NeuroHead::~NeuroHead() = default;

std::unique_ptr<ExitPolicy> open_exit_policy(const std::string& weights, double threshold) {
  if (!weights.empty() && std::filesystem::is_regular_file(weights)) {
    return std::make_unique<NeuroHead>(weights);
  }
  return std::make_unique<EarlyExit>(threshold);
}

std::unique_ptr<ExitDecision> NeuroHead::decide(double entropy, std::uint32_t token,
                                                const pl::softai::synode::protocol::Frame& remote) const {
  const float features[2] = {static_cast<float>(token > 1000 ? 1000 : token) / 1000.0f, static_cast<float>(entropy)};
  float score = 0.0f;
  if (engine_->forward(engine_->handle, features, 2, &score, 1) != 0) {
    throw std::runtime_error("engine_forward failed");
  }
  if (score >= 0.5f) {
    return std::make_unique<LocalToken>(token);
  }
  return std::make_unique<RemoteFrame>(remote);
}

}  // namespace pl::softai::synode::core
