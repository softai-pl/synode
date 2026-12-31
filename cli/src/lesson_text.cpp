#include "lesson_text.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace pl::softai::synode::cli {
namespace {

float clamp_label(const std::string& raw, float fallback) {
  try {
    const float value = std::stof(raw);
    if (value < 0.f) {
      return 0.f;
    }
    if (value > 1.f) {
      return 1.f;
    }
    return value;
  } catch (...) {
    return fallback;
  }
}

}  // namespace

Lesson parse_lesson(const std::string& teacher, const TeachRequest& request, const std::string& reply) {
  std::string supplement = request.note;
  float label = request.label.value_or(0.5f);
  if (!reply.empty()) {
    std::string line;
    for (std::size_t i = 0; i <= reply.size(); ++i) {
      if (i == reply.size() || reply[i] == '\n' || reply[i] == '\r') {
        std::string trimmed = line;
        while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '\t')) {
          trimmed.erase(trimmed.begin());
        }
        if (trimmed.rfind("label:", 0) == 0) {
          label = clamp_label(trimmed.substr(6), label);
        } else if (trimmed.rfind("supplement:", 0) == 0) {
          supplement = trimmed.substr(11);
          while (!supplement.empty() && (supplement.front() == ' ' || supplement.front() == '\t')) {
            supplement.erase(supplement.begin());
          }
        }
        line.clear();
        if (i < reply.size() && reply[i] == '\r' && i + 1 < reply.size() && reply[i + 1] == '\n') {
          ++i;
        }
      } else {
        line.push_back(reply[i]);
      }
    }
    if (supplement.empty()) {
      supplement = reply;
    }
  }
  if (request.label) {
    label = *request.label;
  }
  return Lesson{teacher, request.note, supplement, label};
}

std::string json_quote(const std::string& text) {
  std::string out = "\"";
  for (const char ch : text) {
    if (ch == '\\' || ch == '"') {
      out.push_back('\\');
      out.push_back(ch);
    } else if (ch == '\n') {
      out += "\\n";
    } else if (ch != '\r') {
      out.push_back(ch);
    }
  }
  out.push_back('"');
  return out;
}

std::string json_field(const std::string& json, const std::string& key) {
  const std::string needle = "\"" + key + "\"";
  const auto at = json.find(needle);
  if (at == std::string::npos) {
    return {};
  }
  const auto colon = json.find(':', at + needle.size());
  if (colon == std::string::npos) {
    return {};
  }
  const auto start = json.find('"', colon + 1);
  if (start == std::string::npos) {
    return {};
  }
  std::string out;
  for (std::size_t i = start + 1; i < json.size(); ++i) {
    const char ch = json[i];
    if (ch == '\\' && i + 1 < json.size()) {
      const char next = json[++i];
      out.push_back(next == 'n' ? '\n' : next);
      continue;
    }
    if (ch == '"') {
      break;
    }
    out.push_back(ch);
  }
  return out;
}

std::string flatten_row(std::string text) {
  for (char& ch : text) {
    if (ch == '\t' || ch == '\n' || ch == '\r') {
      ch = ' ';
    }
  }
  return text;
}

std::string TeachRequest::prompt() const {
  std::string text = "System: " + system + "\nDocumentation:\n" + docs + "\nLogs:\n" + logs + "\nGaps:\n";
  for (const Finding& finding : findings) {
    text += finding.kind + " " + finding.subject + "\n";
  }
  text += "Operator note:\n" + note + "\nReply with two lines only:\nlabel: <0..1>\nsupplement: <documentation the logs are missing>\n";
  return text;
}

std::string Lesson::line() const {
  char label_text[32];
  std::snprintf(label_text, sizeof(label_text), "%g", static_cast<double>(label));
  return "lesson: " + teacher + " label " + label_text;
}

}  // namespace pl::softai::synode::cli
