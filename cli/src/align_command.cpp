#include "pl/softai/synode/cli/command.hpp"

#include "pl/softai/synode/cli/align.hpp"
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
    const Flags flags = parse_flags(args, {"workspace", "docs", "note", "itsm", "label", "runtime-extra"});
    const auto workspace = workspace_of(flags);
    const auto docs = flags.values.count("docs") == 0 ? workspace / "docs" / "modules.md"
                                                      : std::filesystem::path(flags.values.at("docs"));
    const std::string adapter = flags.values.count("itsm") == 0 ? "jira" : flags.values.at("itsm");
    const std::string extra = flags.values.count("runtime-extra") == 0 ? "" : flags.values.at("runtime-extra");
    const auto report = align_workspace(workspace, docs, extra);
    std::cout << render_alignment(report, adapter);
    if (flags.values.count("note") != 0) {
      const auto notes = workspace / ".synode" / "lessons.txt";
      const auto samples = workspace / ".synode" / "align-lessons.tsv";
      std::filesystem::create_directories(notes.parent_path());
      std::ofstream note_out(notes, std::ios::app);
      note_out << flags.values.at("note") << '\n';
      std::ifstream docs_in(docs);
      const std::string manual = docs_in ? std::string(std::istreambuf_iterator<char>(docs_in), std::istreambuf_iterator<char>())
                                         : std::string();
      const std::string label = flags.values.count("label") == 0 ? "0.3" : flags.values.at("label");
      std::string docs_row = manual + " " + flags.values.at("note");
      std::string runtime_row = render_alignment(report, adapter);
      for (char& ch : docs_row) {
        if (ch == '\t' || ch == '\n') {
          ch = ' ';
        }
      }
      for (char& ch : runtime_row) {
        if (ch == '\t' || ch == '\n') {
          ch = ' ';
        }
      }
      std::ofstream sample_out(samples, std::ios::app);
      sample_out << label << '\t' << docs_row << '\t' << runtime_row << '\n';
      std::cout << "taught: " << samples.string() << '\n';
    }
    return 0;
  }
};

}  // namespace

std::unique_ptr<Command> create_align_command() { return std::make_unique<AlignCommand>(); }

}  // namespace pl::softai::synode::cli
