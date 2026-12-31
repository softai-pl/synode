#pragma once

#include "pl/softai/synode/cli/align.hpp"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace pl::softai::synode::cli {

struct TeachRequest {
  std::string system;
  std::string docs;
  std::string logs;
  std::vector<Finding> findings;
  std::string note;
  std::optional<float> label;

  std::string prompt() const;
};

struct Lesson {
  std::string teacher;
  std::string note;
  std::string supplement;
  float label{0.5f};

  std::string line() const;
};

// Strategy: one teacher turns a gap report and an operator note into a lesson.
class LessonTeacher {
 public:
  virtual ~LessonTeacher() = default;
  virtual const char* name() const = 0;
  virtual Lesson teach(const TeachRequest& request) const = 0;
};

// Factory Method catalog: operator, Janusz/Ollama, Grok, Claude, OpenAI, Antigravity.
class TeacherCatalog {
 public:
  using Factory = std::function<std::unique_ptr<LessonTeacher>(const std::map<std::string, std::string>&)>;

  void add(std::string name, Factory factory);
  std::vector<std::string> names() const;
  std::unique_ptr<LessonTeacher> open(const std::string& name,
                                      const std::map<std::string, std::string>& flags) const;
  static void register_standard(TeacherCatalog& catalog);

 private:
  struct Entry {
    std::string name;
    Factory factory;
  };
  std::vector<Entry> entries_;
};

std::vector<std::string> teach_alignment(const std::map<std::string, std::string>& flags, const AlignmentReport& report,
                                         const std::string& docs, const std::string& runtime);

}  // namespace pl::softai::synode::cli
