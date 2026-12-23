#include "pl/softai/synode/core/local_step.hpp"

#include "pl/softai/synode/core/tree_draft.hpp"

#include <cmath>
#include <fstream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace pl::softai::synode::core {
namespace {

std::optional<std::string> raw_value(const std::filesystem::path& path, const std::string& key) {
  std::ifstream in(path);
  if (!in) {
    return std::nullopt;
  }
  const std::string prefix = key + " = ";
  std::string line;
  while (std::getline(in, line)) {
    if (line.rfind(prefix, 0) != 0) {
      continue;
    }
    std::string value = line.substr(prefix.size());
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
      value = value.substr(1, value.size() - 2);
    }
    return value;
  }
  return std::nullopt;
}

void collect_leaves(const SpeculativeNode& node, std::vector<std::uint32_t>& leaves) {
  if (node.children().empty()) {
    leaves.push_back(node.token_id());
    return;
  }
  for (const SpeculativeNode& child : node.children()) {
    collect_leaves(child, leaves);
  }
}

}  // namespace

RecordedStep::RecordedStep(DecodeStep step) : step_(step) {
  if (step_.entropy < 0.0 || step_.entropy > 1.0) {
    throw std::runtime_error("recorded entropy must be between 0 and 1");
  }
}

DecodeStep RecordedStep::current() const { return step_; }

DraftStep::DraftStep(std::uint32_t token, std::uint32_t depth, std::uint32_t branch_factor)
    : token_(token), depth_(depth), branch_factor_(branch_factor) {
  if (depth_ == 0) {
    throw std::runtime_error("draft depth must be at least 1");
  }
}

DecodeStep DraftStep::current() const {
  const FixedBranchDraft draft(branch_factor_);
  const SpeculativeNode tree = draft.draft(token_, depth_);
  return DecodeStep{token_, leaf_entropy(tree)};
}

double leaf_entropy(const SpeculativeNode& tree) {
  std::vector<std::uint32_t> leaves;
  collect_leaves(tree, leaves);
  if (leaves.size() <= 1) {
    return 0.0;
  }
  std::map<std::uint32_t, int> counts;
  for (const std::uint32_t token : leaves) {
    counts[token] += 1;
  }
  const double total = static_cast<double>(leaves.size());
  double entropy = 0.0;
  for (const auto& entry : counts) {
    const double p = static_cast<double>(entry.second) / total;
    entropy -= p * std::log2(p);
  }
  const double ceiling = std::log2(static_cast<double>(counts.size()));
  if (ceiling <= 0.0) {
    return 0.0;
  }
  const double normalized = entropy / ceiling;
  if (normalized < 0.0) {
    return 0.0;
  }
  if (normalized > 1.0) {
    return 1.0;
  }
  return normalized;
}

void write_step(const std::filesystem::path& workspace, const DecodeStep& step) {
  if (step.entropy < 0.0 || step.entropy > 1.0) {
    throw std::runtime_error("recorded entropy must be between 0 and 1");
  }
  const auto dir = workspace / ".synode";
  std::filesystem::create_directories(dir);
  const auto path = dir / "step.toml";
  std::ofstream out(path);
  if (!out) {
    throw std::runtime_error("cannot write " + path.string());
  }
  out << "token = " << step.token << "\n";
  out << "entropy = " << step.entropy << "\n";
}

std::unique_ptr<StepSource> open_step_source(const std::filesystem::path& workspace, std::uint32_t depth) {
  const auto path = workspace / ".synode" / "step.toml";
  const auto token_text = raw_value(path, "token");
  const auto entropy_text = raw_value(path, "entropy");
  const std::uint32_t token = token_text ? static_cast<std::uint32_t>(std::stoul(*token_text)) : 1;
  if (entropy_text) {
    return std::make_unique<RecordedStep>(DecodeStep{token, std::stod(*entropy_text)});
  }
  return std::make_unique<DraftStep>(token, depth, 2);
}

}  // namespace pl::softai::synode::core
