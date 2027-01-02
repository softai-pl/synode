#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/learn_catalog.hpp"
#include "pl/softai/synode/cli/teach.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <thread>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return 1;
}

int serve_once(int fd, const std::string& body) {
  const int client = accept(fd, nullptr, nullptr);
  if (client < 0) {
    return 1;
  }
  char buffer[2048];
  recv(client, buffer, sizeof(buffer), 0);
  const std::string response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
                               std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
  send(client, response.data(), response.size(), 0);
  close(client);
  return 0;
}

}  // namespace

int main() {
  using pl::softai::synode::cli::CommandCatalog;
  using pl::softai::synode::cli::TeachRequest;
  using pl::softai::synode::cli::TeacherCatalog;
  using pl::softai::synode::cli::register_commands;

  CommandCatalog commands;
  register_commands(commands);
  if (commands.create("align") == nullptr) {
    return fail("align command is missing");
  }

  TeacherCatalog catalog;
  TeacherCatalog::register_standard(catalog);
  const auto names = catalog.names();
  if (names.size() != 6 || names[0] != "operator" || names[1] != "janusz" || names[5] != "antigravity") {
    return fail("teacher catalog is missing a registered teacher");
  }
  if (catalog.open("grok", {})->name() != std::string("grok")) {
    return fail("unlinked grok lost its name");
  }
  TeachRequest blank;
  blank.system = "synode";
  const auto unlinked = catalog.open("grok", {})->teach(blank);
  if (unlinked.supplement.find("not linked") == std::string::npos) {
    return fail("grok without a token was treated as linked\n" + unlinked.supplement);
  }
  if (catalog.open("antigravity", {})->teach(blank).supplement.find("not linked") == std::string::npos) {
    return fail("antigravity without a URL was treated as linked");
  }

  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  int reuse = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(0);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
  if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || listen(fd, 1) != 0) {
    return fail("janusz stub did not listen");
  }
  socklen_t size = sizeof(addr);
  getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &size);
  const int port = ntohs(addr.sin_port);
  const std::string reply = "{\"message\":{\"content\":\"label: 0.3\\nsupplement: daemon should be documented as running\"}}";
  std::thread worker([&] { serve_once(fd, reply); });

  TeachRequest request;
  request.system = "synode";
  request.docs = "cli starts synode daemon";
  request.logs = "daemon: not running";
  request.note = "daemon should be running";
  std::map<std::string, std::string> flags;
  flags["teacher-url"] = "http://127.0.0.1:" + std::to_string(port) + "/api/chat";
  flags["teacher-model"] = "qwen2.5:7b";
  const auto lesson = catalog.open("janusz", flags)->teach(request);
  worker.join();
  close(fd);
  if (lesson.teacher != "janusz" || lesson.supplement.find("daemon") == std::string::npos) {
    return fail("janusz did not read the local Ollama reply\n" + lesson.supplement);
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-teach-test";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace / "docs");
  {
    std::ofstream docs(workspace / "docs" / "modules.md");
    docs << "cli starts `synode daemon` and `synode console`.\n";
  }
  commands.create("init")->run({"--profile", "enterprise", "--workspace", workspace.string()});
  const int taught = commands.create("align")->run({"--workspace", workspace.string(), "--teacher", "operator", "--note",
                                                    "daemon should be running", "--label", "0.2"});
  const auto samples = workspace / ".synode" / "align-lessons.tsv";
  std::ifstream in(samples);
  std::string row;
  std::getline(in, row);
  using pl::softai::synode::cli::LearnCatalog;
  LearnCatalog ledger(workspace / ".synode" / "learn.sqlite");
  const auto recent = ledger.recent_lessons(3);
  std::filesystem::remove_all(workspace);
  if (taught != 0 || row.rfind("0.2\t", 0) != 0 || row.find("daemon") == std::string::npos) {
    return fail("operator lesson was not stored\n" + row);
  }
  if (recent.empty() || recent.front().find("operator") == std::string::npos) {
    return fail("sqlite catalog did not keep the operator lesson");
  }
  return 0;
}
