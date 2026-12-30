#pragma once

#include <filesystem>
#include <string>

namespace pl::softai::synode::cli {

// Facade (GoF): loopback HTTP console over the existing operator commands.
class ConsoleServer {
 public:
  ConsoleServer(std::filesystem::path workspace, std::string listen);
  ~ConsoleServer();
  ConsoleServer(const ConsoleServer&) = delete;
  ConsoleServer& operator=(const ConsoleServer&) = delete;

  void start();
  void stop();
  int port() const;

 private:
  struct Impl;
  Impl* impl_;
};

}  // namespace pl::softai::synode::cli
