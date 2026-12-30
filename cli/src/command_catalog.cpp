#include "pl/softai/synode/cli/command.hpp"

#include <stdexcept>

namespace pl::softai::synode::cli {

std::unique_ptr<Command> create_init_command();
std::unique_ptr<Command> create_up_command();
std::unique_ptr<Command> create_status_command();
std::unique_ptr<Command> create_step_command();
std::unique_ptr<Command> create_console_command();
std::unique_ptr<Command> create_daemon_command();
std::unique_ptr<Command> create_align_command();

void CommandCatalog::add(const char* name, Factory factory) {
  for (const auto& entry : entries_) {
    if (std::string(entry.name) == name) {
      throw std::runtime_error("command is already registered");
    }
  }
  entries_.push_back(Entry{name, factory});
}

std::unique_ptr<Command> CommandCatalog::create(const std::string& name) const {
  for (const auto& entry : entries_) {
    if (entry.name == name) {
      return entry.factory();
    }
  }
  return nullptr;
}

std::string CommandCatalog::names() const {
  std::string out;
  for (const auto& entry : entries_) {
    if (!out.empty()) {
      out += ", ";
    }
    out += entry.name;
  }
  return out;
}

void register_commands(CommandCatalog& catalog) {
  catalog.add("init", create_init_command);
  catalog.add("up", create_up_command);
  catalog.add("status", create_status_command);
  catalog.add("step", create_step_command);
  catalog.add("console", create_console_command);
  catalog.add("daemon", create_daemon_command);
  catalog.add("align", create_align_command);
}

}  // namespace pl::softai::synode::cli
