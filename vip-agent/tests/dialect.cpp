#include "pl/softai/synode/cli/status.hpp"
#include "pl/softai/synode/core/tree_codec.hpp"
#include "pl/softai/synode/core/tree_draft.hpp"
#include "pl/softai/synode/protocol/opcode.hpp"
#include "pl/softai/synode/vip/twin.hpp"

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return EXIT_FAILURE;
}

bool contains_prose(const std::vector<std::uint8_t>& bytes) {
  const std::string text(bytes.begin(), bytes.end());
  for (std::size_t i = 1; i + 1 < text.size(); ++i) {
    const bool left = std::isalpha(static_cast<unsigned char>(text[i - 1])) != 0;
    const bool space = text[i] == ' ';
    const bool right = std::isalpha(static_cast<unsigned char>(text[i + 1])) != 0;
    if (left && space && right) {
      return true;
    }
  }
  return false;
}

}  // namespace

int main() {
  using pl::softai::synode::cli::render_status;
  using pl::softai::synode::core::FixedBranchDraft;
  using pl::softai::synode::core::TreeCodec;
  using pl::softai::synode::protocol::OpcodeCatalog;
  using pl::softai::synode::protocol::register_standard_opcodes;
  using pl::softai::synode::vip::UserTwin;

  const std::string sentence = "keep the functions short";
  const auto workspace = std::filesystem::temp_directory_path() / "synode-dialect";
  std::filesystem::remove_all(workspace);
  UserTwin twin;
  twin.write_local(workspace, sentence);
  OpcodeCatalog opcodes;
  register_standard_opcodes(opcodes);
  const auto intent = twin.distill(opcodes);
  if (contains_prose(intent.payload) ||
      std::string(intent.payload.begin(), intent.payload.end()).find(sentence) != std::string::npos) {
    return fail("intent_distill payload contains a sentence");
  }

  const FixedBranchDraft draft(2);
  const TreeCodec codec;
  const auto tree_payload = codec.encode(draft.draft(1, 3));
  if (contains_prose(tree_payload)) {
    return fail("speculative_tree payload contains a sentence");
  }

  {
    std::filesystem::create_directories(workspace);
    std::ofstream config(workspace / "synode.toml");
    config << "id = \"node-workstation-01\"\nprofile = \"enterprise\"\n";
  }
  const std::string status = render_status(workspace);
  if (status.find("daemon: not running") == std::string::npos || status.find("session: not started") == std::string::npos) {
    return fail("status stopped speaking to the operator\n" + status);
  }
  std::filesystem::remove_all(workspace);
  return EXIT_SUCCESS;
}
