#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/console.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << '\n';
  return 1;
}

std::string http(int port, const std::string& request) {
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<std::uint16_t>(port));
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
  if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    close(fd);
    throw std::runtime_error("console connect failed");
  }
  send(fd, request.data(), request.size(), 0);
  std::string response;
  char buffer[1024];
  while (true) {
    const auto n = recv(fd, buffer, sizeof(buffer), 0);
    if (n <= 0) {
      break;
    }
    response.append(buffer, static_cast<std::size_t>(n));
  }
  close(fd);
  return response;
}

}  // namespace

int main() {
  using pl::softai::synode::cli::CommandCatalog;
  using pl::softai::synode::cli::ConsoleServer;
  using pl::softai::synode::cli::register_commands;

  CommandCatalog commands;
  register_commands(commands);
  if (commands.create("console") == nullptr) {
    return fail("console command is missing");
  }

  const auto workspace = std::filesystem::temp_directory_path() / "synode-console-test";
  std::filesystem::remove_all(workspace);
  std::filesystem::create_directories(workspace);

  ConsoleServer server(workspace, "127.0.0.1:0");
  server.start();
  const auto page = http(server.port(), "GET / HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n");
  if (page.find("Konsola węzła") == std::string::npos) {
    server.stop();
    return fail("console page is missing the operator heading\n" + page);
  }
  const auto missing = http(server.port(), "GET /api/status HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n");
  if (missing.find("synode init") == std::string::npos) {
    server.stop();
    return fail("status before init did not ask for synode.toml\n" + missing);
  }
  const std::string init_body = "profile=enterprise";
  const auto init = http(server.port(),
                         "POST /api/init HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
                             std::to_string(init_body.size()) + "\r\n\r\n" + init_body);
  if (init.find("profile: enterprise") == std::string::npos) {
    server.stop();
    return fail("init did not record the enterprise profile\n" + init);
  }
  const std::string step_body = "token=11&entropy=0.10";
  http(server.port(),
       "POST /api/step HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
           std::to_string(step_body.size()) + "\r\n\r\n" + step_body);
  const std::string up_body = "core-endpoint=quic://core.softai.internal:4433&mesh=peer&connector=loopback";
  const auto up = http(server.port(),
                       "POST /api/up HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
                           std::to_string(up_body.size()) + "\r\n\r\n" + up_body);
  if (up.find("exit: local") == std::string::npos || up.find("daemon: not running") == std::string::npos) {
    server.stop();
    std::filesystem::remove_all(workspace);
    return fail("up did not keep the recorded local step\n" + up);
  }
  const std::string remote_step = "token=11&entropy=1";
  http(server.port(),
       "POST /api/step HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
           std::to_string(remote_step.size()) + "\r\n\r\n" + remote_step);
  const std::string google_body = "core-endpoint=quic://core.softai.internal:4433&mesh=peer&connector=google";
  const auto google = http(server.port(),
                           "POST /api/up HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
                               std::to_string(google_body.size()) + "\r\n\r\n" + google_body);
  const auto kept = http(server.port(), "GET /api/status HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n");
  server.stop();
  std::filesystem::remove_all(workspace);
  if (google.find("google sdk is not linked") == std::string::npos) {
    return fail("unlinked google connector was accepted\n" + google);
  }
  if (kept.find("exit: local") == std::string::npos || kept.find("step_entropy: 0.1") == std::string::npos) {
    return fail("failed google up erased the previous session\n" + kept);
  }
  return 0;
}
