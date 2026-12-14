#pragma once

#include "pl/softai/synode/protocol/frame.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace pl::softai::synode::connectors {

class FrameAdapter {
 public:
  virtual ~FrameAdapter() = default;
  virtual const char* name() const = 0;
  virtual pl::softai::synode::protocol::Frame respond(
      const pl::softai::synode::protocol::Frame& request) const = 0;
};

class AdapterCatalog {
 public:
  using Factory = std::unique_ptr<FrameAdapter> (*)();

  void add(Factory factory);
  std::unique_ptr<FrameAdapter> create(const std::string& name) const;
  std::string names() const;

 private:
  std::vector<Factory> factories_;
};

void register_adapters(AdapterCatalog& catalog);

}  // namespace pl::softai::synode::connectors
