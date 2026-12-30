#include "pl/softai/synode/cli/align.hpp"
#include "pl/softai/synode/cli/command.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return 1;
}

}  // namespace

int main() {
  using pl::softai::synode::cli::CommandCatalog;
  using pl::softai::synode::cli::align_workspace;
  using pl::softai::synode::cli::register_commands;
  using pl::softai::synode::cli::render_alignment;

  CommandCatalog commands;
  register_commands(commands);
  if (commands.create("align") == nullptr) {
    return fail("align command is missing");
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-align-test";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace);
  if (commands.create("init")->run({"--profile", "enterprise", "--workspace", workspace.string()}) != 0) {
    return fail("init failed");
  }

  const auto docs = workspace / "modules.md";
  {
    std::ofstream out(docs);
    out << "cli starts `synode daemon` and `synode console`. protocol and mesh stay in the tree.\n";
    out << "Still only a goal: a QUIC library and CUDA.\n";
  }

  const auto report = align_workspace(workspace, docs);
  const std::string text = render_alignment(report);
  std::filesystem::remove_all(workspace);
  if (text.find("finding: silent-component daemon") == std::string::npos) {
    return fail("align did not report the idle daemon\n" + text);
  }
  if (text.find("ticket: jira | SYNODE silent-component daemon") == std::string::npos) {
    return fail("align did not draft a ticket\n" + text);
  }
  if (text.find("documented-absent") == std::string::npos) {
    return fail("align did not report documented goals that are not running\n" + text);
  }
  if (text.find("architect:") == std::string::npos || text.find("daemon") == std::string::npos) {
    return fail("align did not ask the architect agent\n" + text);
  }
  return 0;
}
