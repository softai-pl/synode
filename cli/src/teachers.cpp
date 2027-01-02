#include "pl/softai/synode/cli/teach.hpp"
#include "pl/softai/synode/cli/learn_catalog.hpp"

#include "chat_transport.hpp"
#include "lesson_text.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace pl::softai::synode::cli {
namespace {

std::string flag_or(const std::map<std::string, std::string>& flags, const std::string& key, const std::string& fallback) {
  const auto found = flags.find(key);
  if (found == flags.end() || found->second.empty()) {
    return fallback;
  }
  return found->second;
}

std::string token_of(const std::map<std::string, std::string>& flags) {
  return flag_or(flags, "teacher-token", "");
}

class OperatorTeacher final : public LessonTeacher {
 public:
  const char* name() const override { return "operator"; }

  Lesson teach(const TeachRequest& request) const override {
    return parse_lesson(name(), request, "supplement: " + request.note);
  }
};

// Null Object: the provider is registered, and the operator has not supplied its URL or key.
class UnlinkedTeacher final : public LessonTeacher {
 public:
  explicit UnlinkedTeacher(std::string name) : name_(std::move(name)) {}

  const char* name() const override { return name_.c_str(); }

  Lesson teach(const TeachRequest& request) const override {
    const std::string supplement = request.note.empty() ? name_ + " is registered and not linked" : request.note;
    return Lesson{name_, request.note, supplement, request.label.value_or(0.5f)};
  }

 private:
  std::string name_;
};

// Template Method: POST one chat request, then parse the provider reply.
class ChatTeacher : public LessonTeacher {
 public:
  Lesson teach(const TeachRequest& request) const override {
    const auto transport = ChatTransports::open(endpoint());
    const std::string reply = transport->post(endpoint(), headers(), body(request.prompt()));
    return parse_lesson(name(), request, parse(reply));
  }

 protected:
  virtual std::string endpoint() const = 0;
  virtual std::map<std::string, std::string> headers() const = 0;
  virtual std::string body(const std::string& prompt) const = 0;
  virtual std::string parse(const std::string& response) const = 0;
};

class JanuszTeacher final : public ChatTeacher {
 public:
  JanuszTeacher(std::string url, std::string model) : url_(std::move(url)), model_(std::move(model)) {}

  const char* name() const override { return "janusz"; }

 protected:
  std::string endpoint() const override { return url_; }
  std::map<std::string, std::string> headers() const override { return {}; }
  std::string body(const std::string& prompt) const override {
    return "{\"model\":" + json_quote(model_) +
           ",\"stream\":false,\"messages\":[{\"role\":\"system\",\"content\":" +
           json_quote("You teach SYNODE. Reply with label and supplement only.") +
           "},{\"role\":\"user\",\"content\":" + json_quote(prompt) + "}]}";
  }
  std::string parse(const std::string& response) const override { return json_field(response, "content"); }

 private:
  std::string url_;
  std::string model_;
};

class OpenAiChatTeacher : public ChatTeacher {
 public:
  OpenAiChatTeacher(std::string name, std::string url, std::string model, std::string token)
      : name_(std::move(name)), url_(std::move(url)), model_(std::move(model)), token_(std::move(token)) {}

  const char* name() const override { return name_.c_str(); }

 protected:
  std::string endpoint() const override { return url_; }
  std::map<std::string, std::string> headers() const override { return {{"Authorization", "Bearer " + token_}}; }
  std::string body(const std::string& prompt) const override {
    return "{\"model\":" + json_quote(model_) + ",\"messages\":[{\"role\":\"user\",\"content\":" + json_quote(prompt) +
           "}]}";
  }
  std::string parse(const std::string& response) const override { return json_field(response, "content"); }

 private:
  std::string name_;
  std::string url_;
  std::string model_;
  std::string token_;
};

class GrokTeacher final : public OpenAiChatTeacher {
 public:
  GrokTeacher(std::string url, std::string model, std::string token)
      : OpenAiChatTeacher("grok", std::move(url), std::move(model), std::move(token)) {}
};

class OpenAiTeacher final : public OpenAiChatTeacher {
 public:
  OpenAiTeacher(std::string url, std::string model, std::string token)
      : OpenAiChatTeacher("openai", std::move(url), std::move(model), std::move(token)) {}
};

class AntigravityTeacher final : public OpenAiChatTeacher {
 public:
  AntigravityTeacher(std::string url, std::string model, std::string token)
      : OpenAiChatTeacher("antigravity", std::move(url), std::move(model), std::move(token)) {}
};

class ClaudeTeacher final : public ChatTeacher {
 public:
  ClaudeTeacher(std::string url, std::string model, std::string token)
      : url_(std::move(url)), model_(std::move(model)), token_(std::move(token)) {}

  const char* name() const override { return "claude"; }

 protected:
  std::string endpoint() const override { return url_; }
  std::map<std::string, std::string> headers() const override {
    return {{"x-api-key", token_}, {"anthropic-version", "2023-06-01"}};
  }
  std::string body(const std::string& prompt) const override {
    return "{\"model\":" + json_quote(model_) + ",\"max_tokens\":800,\"messages\":[{\"role\":\"user\",\"content\":" +
           json_quote(prompt) + "}]}";
  }
  std::string parse(const std::string& response) const override { return json_field(response, "text"); }

 private:
  std::string url_;
  std::string model_;
  std::string token_;
};

std::unique_ptr<LessonTeacher> linked(const std::string& name, const std::map<std::string, std::string>& flags,
                                      TeacherCatalog::Factory factory) {
  if (token_of(flags).empty()) {
    return std::make_unique<UnlinkedTeacher>(name);
  }
  return factory(flags);
}

}  // namespace

void TeacherCatalog::add(std::string name, Factory factory) {
  entries_.push_back(Entry{std::move(name), std::move(factory)});
}

std::vector<std::string> TeacherCatalog::names() const {
  std::vector<std::string> names;
  for (const auto& entry : entries_) {
    names.push_back(entry.name);
  }
  return names;
}

std::unique_ptr<LessonTeacher> TeacherCatalog::open(const std::string& name,
                                                    const std::map<std::string, std::string>& flags) const {
  for (const auto& entry : entries_) {
    if (entry.name == name) {
      return entry.factory(flags);
    }
  }
  throw std::runtime_error("unknown teacher: " + name);
}

void TeacherCatalog::register_standard(TeacherCatalog& catalog) {
  catalog.add("operator", [](const std::map<std::string, std::string>&) { return std::make_unique<OperatorTeacher>(); });
  catalog.add("janusz", [](const std::map<std::string, std::string>& flags) {
    return std::make_unique<JanuszTeacher>(flag_or(flags, "teacher-url", "http://127.0.0.1:11434/api/chat"),
                                           flag_or(flags, "teacher-model", "qwen2.5:7b"));
  });
  catalog.add("grok", [](const std::map<std::string, std::string>& flags) {
    return linked("grok", flags, [](const std::map<std::string, std::string>& linked_flags) {
      return std::make_unique<GrokTeacher>(flag_or(linked_flags, "teacher-url", "https://api.x.ai/v1/chat/completions"),
                                           flag_or(linked_flags, "teacher-model", "grok-2"), token_of(linked_flags));
    });
  });
  catalog.add("claude", [](const std::map<std::string, std::string>& flags) {
    return linked("claude", flags, [](const std::map<std::string, std::string>& linked_flags) {
      return std::make_unique<ClaudeTeacher>(flag_or(linked_flags, "teacher-url", "https://api.anthropic.com/v1/messages"),
                                             flag_or(linked_flags, "teacher-model", "claude-3-5-sonnet-latest"),
                                             token_of(linked_flags));
    });
  });
  catalog.add("openai", [](const std::map<std::string, std::string>& flags) {
    return linked("openai", flags, [](const std::map<std::string, std::string>& linked_flags) {
      return std::make_unique<OpenAiTeacher>(
          flag_or(linked_flags, "teacher-url", "https://api.openai.com/v1/chat/completions"),
          flag_or(linked_flags, "teacher-model", "gpt-4.1"), token_of(linked_flags));
    });
  });
  catalog.add("antigravity", [](const std::map<std::string, std::string>& flags) {
    const std::string url = flag_or(flags, "teacher-url", "");
    if (url.empty() || token_of(flags).empty()) {
      return std::unique_ptr<LessonTeacher>(std::make_unique<UnlinkedTeacher>("antigravity"));
    }
    return std::unique_ptr<LessonTeacher>(
        std::make_unique<AntigravityTeacher>(url, flag_or(flags, "teacher-model", "antigravity"), token_of(flags)));
  });
}

std::vector<std::string> teach_alignment(const std::map<std::string, std::string>& flags, const AlignmentReport& report,
                                         const std::string& docs, const std::string& runtime) {
  const std::string note = flag_or(flags, "note", "");
  const std::string teacher_name = flag_or(flags, "teacher", "");
  if (note.empty() && teacher_name.empty()) {
    return {};
  }
  TeacherCatalog catalog;
  TeacherCatalog::register_standard(catalog);
  const auto teacher = catalog.open(teacher_name.empty() ? "operator" : teacher_name, flags);
  TeachRequest request;
  request.system = "synode";
  request.docs = docs;
  request.logs = runtime;
  request.findings = report.findings;
  request.note = note;
  if (flags.count("label") && !flags.at("label").empty()) {
    request.label = std::stof(flags.at("label"));
  }
  const Lesson lesson = teacher->teach(request);
  std::vector<std::string> lines;
  lines.push_back(lesson.line());
  lines.push_back("supplement: " + lesson.supplement);
  const auto store = flags.count("teach-out") ? std::filesystem::path(flags.at("teach-out")) : std::filesystem::path();
  if (!store.empty()) {
    std::filesystem::create_directories(store.parent_path());
    std::ofstream notes(store.parent_path() / "lessons.txt", std::ios::app);
    notes << lesson.supplement << '\n';
    std::ofstream sample(store, std::ios::app);
    sample << lesson.label << '\t' << flatten_row(docs + " " + lesson.supplement) << '\t' << flatten_row(runtime) << '\n';
    lines.push_back("taught: " + store.string());
    const auto catalog_path = flags.count("learn-db") && !flags.at("learn-db").empty()
                                  ? std::filesystem::path(flags.at("learn-db"))
                                  : store.parent_path() / "learn.sqlite";
    LearnCatalog catalog(catalog_path);
    catalog.record_lesson(lesson, docs, runtime);
    lines.push_back("catalog: " + catalog.path().string());
  }
  return lines;
}

}  // namespace pl::softai::synode::cli
