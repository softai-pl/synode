#include "pl/softai/synode/cli/align.hpp"

#include "daemon_record.hpp"
#include "pl/softai/synode/cli/status.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("cannot read " + path.string());
  }
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::string lowered(std::string text) {
  for (char& ch : text) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return text;
}

bool contains(const std::string& text, const std::string& token) {
  return lowered(text).find(lowered(token)) != std::string::npos;
}

class GapDetector {
 public:
  virtual ~GapDetector() = default;
  virtual void detect(const std::string& docs, const std::string& runtime, std::vector<Finding>& findings) const = 0;
};

class MissingManualDetector final : public GapDetector {
 public:
  void detect(const std::string& docs, const std::string&, std::vector<Finding>& findings) const override {
    if (docs.empty()) {
      findings.push_back({"missing-docs", "modules", "Add docs/modules.md before scoring the node against its documentation."});
    }
  }
};

class SilentComponentDetector final : public GapDetector {
 public:
  void detect(const std::string& docs, const std::string& runtime, std::vector<Finding>& findings) const override {
    const char* components[] = {"daemon", "console", "session"};
    for (const char* component : components) {
      if (contains(docs, component) && !contains(runtime, component)) {
        findings.push_back({"silent-component", component,
                            std::string("Document how ") + component + " is started, then run it or record why it is idle."});
      }
    }
    if (contains(docs, "daemon") && contains(runtime, "daemon: not running")) {
      findings.push_back({"silent-component", "daemon", "Start synode daemon so status can report daemon: running."});
    }
  }
};

class UndocumentedRuntimeDetector final : public GapDetector {
 public:
  void detect(const std::string& docs, const std::string& runtime, std::vector<Finding>& findings) const override {
    if (contains(runtime, "udp-quic") && !contains(docs, "udp")) {
      findings.push_back({"undocumented-log", "udp-quic", "Document the loopback UDP daemon and the udp-quic transport."});
    }
  }
};

class AbsentGoalDetector final : public GapDetector {
 public:
  void detect(const std::string& docs, const std::string&, std::vector<Finding>& findings) const override {
    if (contains(docs, "quic library") && contains(docs, "goal")) {
      findings.push_back({"documented-absent", "quic-library",
                          "The manual still names a QUIC library as a goal. Keep udp-quic labeled as a datagram, not QUIC."});
    }
    if (contains(docs, "cuda") && contains(docs, "goal")) {
      findings.push_back({"documented-absent", "cuda",
                          "CUDA is documented as a goal and is not a running component of this node."});
    }
  }
};

float overlap_score(const std::string& docs, const std::string& runtime) {
  const char* components[] = {"daemon", "console", "protocol", "mesh", "connectors", "status", "session"};
  int documented = 0;
  int seen = 0;
  for (const char* component : components) {
    if (!contains(docs, component)) {
      continue;
    }
    ++documented;
    if (contains(runtime, component)) {
      ++seen;
    }
  }
  if (documented == 0) {
    return 0;
  }
  return static_cast<float>(seen) / static_cast<float>(documented);
}

}  // namespace

AlignmentReport align_workspace(const std::filesystem::path& workspace, const std::filesystem::path& docs,
                               const std::string& runtime_extra) {
  AlignmentReport report;
  const std::string manual = std::filesystem::is_regular_file(docs) ? read_file(docs) : std::string();
  std::string runtime = render_status(workspace);
  if (daemon_running(workspace)) {
    runtime += "daemon\n";
  }
  runtime += runtime_extra;
  const MissingManualDetector missing;
  const SilentComponentDetector silent;
  const UndocumentedRuntimeDetector undocumented;
  const AbsentGoalDetector absent;
  const GapDetector* detectors[] = {&missing, &silent, &undocumented, &absent};
  for (const GapDetector* detector : detectors) {
    detector->detect(manual, runtime, report.findings);
  }
  report.score = overlap_score(manual, runtime);
  return report;
}

std::string render_alignment(const AlignmentReport& report, const std::string& adapter) {
  const std::string ticket = adapter.empty() ? "jira" : adapter;
  std::ostringstream out;
  out << "score: " << report.score << '\n';
  for (const Finding& finding : report.findings) {
    out << "finding: " << finding.kind << ' ' << finding.subject << '\n';
    out << "suggest: " << finding.suggestion << '\n';
    out << "ticket: " << ticket << " | SYNODE " << finding.kind << ' ' << finding.subject << '\n';
  }
  auto role = [&](const char* name, const char* kind, const char* empty) {
    std::string subjects;
    for (const Finding& finding : report.findings) {
      if (finding.kind == kind) {
        if (!subjects.empty()) {
          subjects += ", ";
        }
        subjects += finding.subject;
      }
    }
    out << name << ": " << (subjects.empty() ? empty : subjects) << '\n';
  };
  role("architect", "silent-component", "documented components are visible in status");
  role("developer", "undocumented-log", "runtime parts are named in the documentation");
  role("secops", "documented-absent", "documented goals are not blocking the running node");
  role("reviewer", "missing-docs", "module map and status can be compared");
  return out.str();
}

}  // namespace pl::softai::synode::cli
