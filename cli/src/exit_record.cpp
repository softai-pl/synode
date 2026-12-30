#include "exit_record.hpp"

#include "pl/softai/synode/connectors/adapter.hpp"

#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

class ExitRecorder final : public pl::softai::synode::core::ExitVisitor {
 public:
  explicit ExitRecorder(std::string connector_name) : connector_name_(std::move(connector_name)) {}

  void on_local(const pl::softai::synode::core::LocalToken&) override { record_.exit = "local"; }

  void on_remote(const pl::softai::synode::core::RemoteFrame& frame) override {
    pl::softai::synode::connectors::AdapterCatalog catalog;
    pl::softai::synode::connectors::register_adapters(catalog);
    const auto adapter = catalog.create(connector_name_);
    if (!adapter) {
      throw std::runtime_error("unknown connector '" + connector_name_ + "'. connectors: " + catalog.names());
    }
    const auto reply = adapter->respond(frame.frame());
    record_.exit = "remote";
    record_.connector = adapter->name();
    record_.connector_opcode = std::to_string(reply.opcode);
    record_.connector_payload_bytes = std::to_string(reply.payload.size());
  }

  ExitRecord record() const { return record_; }

 private:
  std::string connector_name_;
  ExitRecord record_;
};

}  // namespace

std::string connector_of(const std::string& requested) {
  if (requested.empty()) {
    return "loopback";
  }
  return requested;
}

ExitRecord record_exit(const pl::softai::synode::core::ExitDecision& decision,
                       const std::string& connector_name) {
  ExitRecorder recorder(connector_of(connector_name));
  decision.accept(recorder);
  return recorder.record();
}

}  // namespace pl::softai::synode::cli
