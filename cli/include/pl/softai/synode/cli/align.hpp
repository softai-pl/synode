#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

struct Finding {
  std::string kind;
  std::string subject;
  std::string suggestion;
};

struct AlignmentReport {
  float score{0};
  std::vector<Finding> findings;
};

// Strategy catalog: compare module documentation with the live workspace status.
AlignmentReport align_workspace(const std::filesystem::path& workspace, const std::filesystem::path& docs);
std::string render_alignment(const AlignmentReport& report);

}  // namespace pl::softai::synode::cli
