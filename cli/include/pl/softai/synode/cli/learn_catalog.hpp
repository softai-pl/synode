#pragma once

#include "pl/softai/synode/cli/teach.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

// Repository: local SQLite ledger. Weight bytes stay in the checkpoint file.
class LearnCatalog {
 public:
  explicit LearnCatalog(std::filesystem::path path);
  void record_lesson(const Lesson& lesson, const std::string& docs, const std::string& runtime);
  void record_checkpoint(const std::filesystem::path& weights, std::optional<float> score,
                         const std::filesystem::path& lessons);
  std::vector<std::string> recent_lessons(int limit) const;
  const std::filesystem::path& path() const { return path_; }

 private:
  std::filesystem::path path_;
};

}  // namespace pl::softai::synode::cli
