#include "pl/softai/synode/cli/command.hpp"

#include <iostream>
#include <vector>

int main(int argc, char** argv) {
  pl::softai::synode::cli::CommandCatalog catalog;
  pl::softai::synode::cli::register_commands(catalog);
  if (argc < 2) {
    std::cerr << "usage: synode <command> [flags]\ncommands: " << catalog.names() << '\n';
    return 1;
  }
  const auto command = catalog.create(argv[1]);
  if (!command) {
    std::cerr << "unknown command '" << argv[1] << "'\ncommands: " << catalog.names() << '\n';
    return 1;
  }
  try {
    const std::vector<std::string> args(argv + 2, argv + argc);
    return command->run(args);
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
  }
}
