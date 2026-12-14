#pragma once

#include <memory>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

// Command: argv selects a type from the catalog. main does not switch on the verb.
class Command {
 public:
  virtual ~Command() = default;
  virtual const char* name() const = 0;
  virtual int run(const std::vector<std::string>& args) = 0;
};

class CommandCatalog {
 public:
  using Factory = std::unique_ptr<Command> (*)();

  void add(const char* name, Factory factory);
  std::unique_ptr<Command> create(const std::string& name) const;
  std::string names() const;

 private:
  struct Entry {
    const char* name;
    Factory factory;
  };
  std::vector<Entry> entries_;
};

void register_commands(CommandCatalog& catalog);

}  // namespace pl::softai::synode::cli
