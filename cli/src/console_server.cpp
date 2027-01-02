#include "pl/softai/synode/cli/console.hpp"
#include "pl/softai/synode/cli/align.hpp"
#include "pl/softai/synode/cli/command.hpp"
#include "pl/softai/synode/cli/status.hpp"
#include "pl/softai/synode/cli/learn_catalog.hpp"
#include "pl/softai/synode/cli/teach.hpp"

#include "console_page.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace pl::softai::synode::cli {
namespace {

struct ListenAddress {
  std::string host;
  int port;
};

ListenAddress parse_listen(const std::string& listen) {
  const auto split = listen.rfind(':');
  if (split == std::string::npos || split == 0 || split + 1 == listen.size()) {
    throw std::runtime_error("listen must be host:port");
  }
  ListenAddress address{listen.substr(0, split), std::stoi(listen.substr(split + 1))};
  if (address.host != "127.0.0.1" && address.host != "localhost") {
    throw std::runtime_error("console listens on loopback only");
  }
  return address;
}

std::string url_decode(const std::string& text) {
  std::string out;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '+') {
      out.push_back(' ');
    } else if (text[i] == '%' && i + 2 < text.size()) {
      out.push_back(static_cast<char>(std::stoi(text.substr(i + 1, 2), nullptr, 16)));
      i += 2;
    } else {
      out.push_back(text[i]);
    }
  }
  return out;
}

std::map<std::string, std::string> parse_form(const std::string& body) {
  std::map<std::string, std::string> fields;
  std::size_t start = 0;
  while (start < body.size()) {
    const auto amp = body.find('&', start);
    const auto pair = body.substr(start, amp == std::string::npos ? std::string::npos : amp - start);
    const auto eq = pair.find('=');
    if (eq != std::string::npos) {
      fields[url_decode(pair.substr(0, eq))] = url_decode(pair.substr(eq + 1));
    }
    if (amp == std::string::npos) {
      break;
    }
    start = amp + 1;
  }
  return fields;
}

std::string json_escape(const std::string& text) {
  std::string out;
  for (const char ch : text) {
    if (ch == '\\' || ch == '"') {
      out.push_back('\\');
    }
    if (ch == '\n') {
      out += "\\n";
    } else {
      out.push_back(ch);
    }
  }
  return out;
}

std::string http_response(int status, const char* type, const std::string& body) {
  const char* phrase = status == 200 ? "OK" : status == 400 ? "Bad Request" : "Not Found";
  std::ostringstream out;
  out << "HTTP/1.1 " << status << ' ' << phrase << "\r\n"
      << "Content-Type: " << type << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Connection: close\r\n\r\n"
      << body;
  return out.str();
}

std::string capture_command(const std::string& name, const std::vector<std::string>& args) {
  CommandCatalog catalog;
  register_commands(catalog);
  const auto command = catalog.create(name);
  if (!command) {
    throw std::runtime_error("unknown command " + name);
  }
  std::ostringstream captured;
  auto* previous = std::cout.rdbuf(captured.rdbuf());
  try {
    command->run(args);
  } catch (...) {
    std::cout.rdbuf(previous);
    throw;
  }
  std::cout.rdbuf(previous);
  return captured.str();
}

std::vector<std::string> workspace_args(const std::filesystem::path& workspace) {
  return {"--workspace", workspace.string()};
}

std::filesystem::path align_script() {
  const std::filesystem::path candidates[] = {
      std::filesystem::current_path() / "neuro" / "align_docs.py",
      std::filesystem::current_path().parent_path() / "neuro" / "align_docs.py",
  };
  for (const auto& candidate : candidates) {
    if (std::filesystem::is_regular_file(candidate)) {
      return candidate;
    }
  }
  return {};
}

std::string run_python(const std::string& command) {
  FILE* pipe = popen(command.c_str(), "r");
  if (pipe == nullptr) {
    return "neuro: trainer did not start";
  }
  std::string out;
  char buffer[256];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    out += buffer;
  }
  const int code = pclose(pipe);
  if (code != 0) {
    return "neuro: train failed";
  }
  return out;
}

std::string retrain_alignment(const std::filesystem::path& workspace, const std::filesystem::path& docs,
                              const std::string& runtime) {
  const auto script = align_script();
  const auto lessons = workspace / ".synode" / "align-lessons.tsv";
  if (script.empty() || !std::filesystem::is_regular_file(lessons)) {
    return "neuro: lesson stored, head not retrained\n";
  }
  const auto weights = workspace / ".synode" / "align.weights";
  const std::string train = "python3 " + script.string() + " --out " + weights.string() + " --extra " + lessons.string() +
                            " --epochs 40";
  const auto trained = run_python(train);
  if (trained.find("saved") == std::string::npos) {
    return trained.back() == '\n' ? trained : trained + "\n";
  }
  std::string flat = runtime;
  for (char& ch : flat) {
    if (ch == '\n' || ch == '"') {
      ch = ' ';
    }
  }
  const std::string scored = run_python("python3 " + script.string() + " --score --out " + weights.string() + " --docs " +
                                        docs.string() + " --runtime \"" + flat + "\"");
  try {
    LearnCatalog catalog(workspace / ".synode" / "learn.sqlite");
    catalog.record_checkpoint(weights, std::stof(scored), lessons);
  } catch (...) {
  }
  return "neuro: " + scored;
}

}  // namespace

struct ConsoleServer::Impl {
  std::filesystem::path workspace;
  ListenAddress address;
  int fd{-1};
  int bound_port{0};
  std::atomic<bool> running{false};
  std::thread worker;

  std::string route(const std::string& method, const std::string& path, const std::string& body) {
    try {
      if (method == "GET" && path == "/") {
        return http_response(200, "text/html; charset=utf-8", console_page());
      }
      if (method == "GET" && path == "/console.css") {
        return http_response(200, "text/css; charset=utf-8", console_css());
      }
      if (method == "GET" && path == "/console.js") {
        return http_response(200, "text/javascript; charset=utf-8", console_js());
      }
      if (method == "GET" && path == "/api/lessons") {
        LearnCatalog catalog(workspace / ".synode" / "learn.sqlite");
        std::string text;
        for (const auto& line : catalog.recent_lessons(20)) {
          text += line;
          text += '\n';
        }
        if (text.empty()) {
          text = "catalog: empty\n";
        }
        return http_response(200, "application/json; charset=utf-8",
                             std::string("{\"lessons\":\"") + json_escape(text) + "\"}");
      }
      if (method == "GET" && path == "/api/teachers") {
        TeacherCatalog catalog;
        TeacherCatalog::register_standard(catalog);
        std::string names;
        for (const auto& name : catalog.names()) {
          if (!names.empty()) {
            names += ",";
          }
          names += name;
        }
        return http_response(200, "application/json; charset=utf-8",
                             std::string("{\"teachers\":\"") + json_escape(names) + "\"}");
      }
      if (method == "GET" && path == "/api/align") {
        const auto docs = workspace / "docs" / "modules.md";
        const auto report = align_workspace(workspace, docs, "console\n");
        return http_response(200, "application/json; charset=utf-8",
                             std::string("{\"align\":\"") + json_escape(render_alignment(report, "jira")) + "\"}");
      }
      if (method == "POST" && path == "/api/teach") {
        const auto fields = parse_form(body);
        const auto docs = fields.count("docs") && !fields.at("docs").empty()
                              ? std::filesystem::path(fields.at("docs"))
                              : workspace / "docs" / "modules.md";
        const std::string adapter = fields.count("itsm") && !fields.at("itsm").empty() ? fields.at("itsm") : "jira";
        const auto report = align_workspace(workspace, docs, "console\n");
        std::string taught = render_alignment(report, adapter);
        const bool has_note = fields.count("note") && !fields.at("note").empty();
        const bool has_teacher = fields.count("teacher") && !fields.at("teacher").empty();
        if (has_note || has_teacher) {
          taught.clear();
          auto args = workspace_args(workspace);
          args.push_back("--docs");
          args.push_back(docs.string());
          args.push_back("--itsm");
          args.push_back(adapter);
          args.push_back("--runtime-extra");
          args.push_back("console");
          if (has_note) {
            args.push_back("--note");
            args.push_back(fields.at("note"));
          }
          if (has_teacher) {
            args.push_back("--teacher");
            args.push_back(fields.at("teacher"));
          }
          if (fields.count("label") && !fields.at("label").empty()) {
            args.push_back("--label");
            args.push_back(fields.at("label"));
          }
          if (fields.count("teacher-url") && !fields.at("teacher-url").empty()) {
            args.push_back("--teacher-url");
            args.push_back(fields.at("teacher-url"));
          }
          if (fields.count("teacher-model") && !fields.at("teacher-model").empty()) {
            args.push_back("--teacher-model");
            args.push_back(fields.at("teacher-model"));
          }
          if (fields.count("teacher-token") && !fields.at("teacher-token").empty()) {
            args.push_back("--teacher-token");
            args.push_back(fields.at("teacher-token"));
          }
          taught += capture_command("align", args);
          taught += retrain_alignment(workspace, docs, taught);
        }
        return http_response(200, "application/json; charset=utf-8",
                             std::string("{\"align\":\"") + json_escape(taught) + "\"}");
      }
      if (method == "GET" && path == "/api/status") {
        try {
          return http_response(200, "application/json; charset=utf-8",
                               std::string("{\"status\":\"") + json_escape(render_status(workspace)) + "\"}");
        } catch (const std::exception& failed) {
          return http_response(200, "application/json; charset=utf-8",
                               std::string("{\"error\":\"") + json_escape(failed.what()) + "\"}");
        }
      }
      if (method == "POST" && (path == "/api/init" || path == "/api/step" || path == "/api/up")) {
        const auto fields = parse_form(body);
        auto args = workspace_args(workspace);
        if (path == "/api/init") {
          args.insert(args.begin(), {"--profile", fields.count("profile") ? fields.at("profile") : "enterprise"});
          capture_command("init", args);
        } else if (path == "/api/step") {
          if (fields.count("token") && fields.count("entropy")) {
            args.push_back("--token");
            args.push_back(fields.at("token"));
            args.push_back("--entropy");
            args.push_back(fields.at("entropy"));
          }
          capture_command("step", args);
        } else {
          args.push_back("--core-endpoint");
          args.push_back(fields.count("core-endpoint") ? fields.at("core-endpoint") : "quic://core.softai.internal:4433");
          args.push_back("--mesh");
          args.push_back(fields.count("mesh") ? fields.at("mesh") : "peer");
          if (fields.count("connector") && !fields.at("connector").empty()) {
            args.push_back("--connector");
            args.push_back(fields.at("connector"));
          }
          capture_command("up", args);
        }
        return http_response(200, "application/json; charset=utf-8",
                             std::string("{\"status\":\"") + json_escape(render_status(workspace)) + "\"}");
      }
      return http_response(404, "text/plain; charset=utf-8", "unknown path");
    } catch (const std::exception& failed) {
      return http_response(400, "application/json; charset=utf-8",
                           std::string("{\"error\":\"") + json_escape(failed.what()) + "\"}");
    }
  }

  void serve() {
    while (running) {
      const int client = accept(fd, nullptr, nullptr);
      if (client < 0) {
        continue;
      }
      std::string request;
      char buffer[1024];
      while (request.find("\r\n\r\n") == std::string::npos) {
        const auto n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) {
          break;
        }
        request.append(buffer, static_cast<std::size_t>(n));
      }
      std::string method;
      std::string path;
      std::istringstream head(request);
      head >> method >> path;
      std::size_t length = 0;
      const auto marker = request.find("Content-Length:");
      if (marker != std::string::npos) {
        length = static_cast<std::size_t>(std::stoul(request.substr(marker + 15)));
      }
      const auto split = request.find("\r\n\r\n");
      std::string body = split == std::string::npos ? "" : request.substr(split + 4);
      while (body.size() < length) {
        const auto n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) {
          break;
        }
        body.append(buffer, static_cast<std::size_t>(n));
      }
      const auto response = route(method, path, body);
      send(client, response.data(), response.size(), 0);
      close(client);
    }
  }
};

ConsoleServer::ConsoleServer(std::filesystem::path workspace, std::string listen)
    : impl_(new Impl{std::move(workspace), parse_listen(listen)}) {}

ConsoleServer::~ConsoleServer() {
  stop();
  delete impl_;
}

void ConsoleServer::start() {
  if (impl_->running) {
    return;
  }
  impl_->fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (impl_->fd < 0) {
    throw std::runtime_error("cannot open console socket");
  }
  int reuse = 1;
  setsockopt(impl_->fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<std::uint16_t>(impl_->address.port));
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
  if (bind(impl_->fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    throw std::runtime_error("cannot bind console");
  }
  if (listen(impl_->fd, 8) != 0) {
    throw std::runtime_error("cannot listen for console");
  }
  socklen_t size = sizeof(addr);
  getsockname(impl_->fd, reinterpret_cast<sockaddr*>(&addr), &size);
  impl_->bound_port = ntohs(addr.sin_port);
  impl_->running = true;
  impl_->worker = std::thread([this] { impl_->serve(); });
}

void ConsoleServer::stop() {
  if (!impl_->running) {
    return;
  }
  impl_->running = false;
  shutdown(impl_->fd, SHUT_RDWR);
  close(impl_->fd);
  impl_->fd = -1;
  if (impl_->worker.joinable()) {
    impl_->worker.join();
  }
}

int ConsoleServer::port() const { return impl_->bound_port; }

}  // namespace pl::softai::synode::cli
