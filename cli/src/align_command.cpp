#include "pl/softai/synode/cli/command.hpp"

#include "pl/softai/synode/cli/align.hpp"
#include "args.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace pl::softai::synode::cli {
namespace {

class AlignCommand final : public Command {
 public:
  const char* name() const override { return "align"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace", "docs", "note"});
    const auto workspace = workspace_of(flags);
    const auto docs = flags.values.count("docs") == 0 ? workspace / "docs" / "modules.md"
                                                      : std::filesystem::path(flags.values.at("docs"));
    std::cout << render_alignment(align_workspace(workspace, docs));
    if (flags.values.count("note") != 0) {
      const auto store = workspace / ".synode" / "lessons.txt";
      std::filesystem::create_directories(store.parent_path());
      std::ofstream out(store, std::ios::app);
      out << flags.values.at("note") << '\n';
      std::cout << "taught: " << store.string() << '\n';
    }
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_align_command() { return std::make_unique<AlignCommand>(); }

}  // namespace pl::softai::synode::cli
