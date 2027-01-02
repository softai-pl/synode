#include "pl/softai/synode/cli/command.hpp"

#include "pl/softai/synode/cli/align.hpp"
#include "pl/softai/synode/cli/teach.hpp"
#include "args.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace pl::softai::synode::cli {
namespace {

class AlignCommand final : public Command {
 public:
  const char* name() const override { return "align"; }

  int run(const std::vector<std::string>& args) override {
    const Flags flags = parse_flags(args, {"workspace", "docs", "note", "itsm", "label", "runtime-extra", "teacher",
                                           "teacher-url", "teacher-model", "teacher-token", "teach-out", "learn-db"});
    const auto workspace = workspace_of(flags);
    const auto docs = flags.values.count("docs") == 0 ? workspace / "docs" / "modules.md"
                                                      : std::filesystem::path(flags.values.at("docs"));
    const std::string adapter = flags.values.count("itsm") == 0 ? "jira" : flags.values.at("itsm");
    const std::string extra = flags.values.count("runtime-extra") == 0 ? "" : flags.values.at("runtime-extra");
    const auto report = align_workspace(workspace, docs, extra);
    const std::string rendered = render_alignment(report, adapter);
    std::cout << rendered;
    std::ifstream docs_in(docs);
    const std::string manual = docs_in ? std::string(std::istreambuf_iterator<char>(docs_in), std::istreambuf_iterator<char>())
                                       : std::string();
    auto teach_flags = flags.values;
    if (teach_flags.count("note") || teach_flags.count("teacher")) {
      teach_flags["teach-out"] = (workspace / ".synode" / "align-lessons.tsv").string();
      for (const auto& line : teach_alignment(teach_flags, report, manual, rendered)) {
        std::cout << line << '\n';
      }
    }
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_align_command() { return std::make_unique<AlignCommand>(); }

}  // namespace pl::softai::synode::cli
