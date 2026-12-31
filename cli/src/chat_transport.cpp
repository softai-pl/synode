#include "chat_transport.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace pl::softai::synode::cli {
namespace {

struct HttpUrl {
  std::string host;
  std::string path;
  int port{80};
};

HttpUrl parse_http_url(const std::string& url) {
  const std::string prefix = "http://";
  if (url.rfind(prefix, 0) != 0) {
    throw std::runtime_error("teacher URL must be http or https");
  }
  const std::string rest = url.substr(prefix.size());
  const auto slash = rest.find('/');
  const std::string hostport = slash == std::string::npos ? rest : rest.substr(0, slash);
  HttpUrl parsed;
  parsed.path = slash == std::string::npos ? "/" : rest.substr(slash);
  const auto colon = hostport.rfind(':');
  if (colon == std::string::npos) {
    parsed.host = hostport;
  } else {
    parsed.host = hostport.substr(0, colon);
    parsed.port = std::stoi(hostport.substr(colon + 1));
  }
  if (parsed.host.empty()) {
    throw std::runtime_error("teacher URL is missing a host");
  }
  return parsed;
}

std::string http_body(const std::string& response) {
  const auto split = response.find("\r\n\r\n");
  if (split == std::string::npos) {
    throw std::runtime_error("teacher reply is not HTTP");
  }
  const std::string head = response.substr(0, split);
  if (head.find("HTTP/1.1 2") == std::string::npos && head.find("HTTP/1.0 2") == std::string::npos) {
    throw std::runtime_error("teacher failed: " + head.substr(0, head.find("\r\n")));
  }
  return response.substr(split + 4);
}

class SocketHttpTransport final : public ChatTransport {
 public:
  std::string post(const std::string& url, const std::map<std::string, std::string>& headers,
                   const std::string& body) const override {
    const HttpUrl parsed = parse_http_url(url);
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* info = nullptr;
    if (getaddrinfo(parsed.host.c_str(), std::to_string(parsed.port).c_str(), &hints, &info) != 0 || info == nullptr) {
      throw std::runtime_error("teacher host did not resolve");
    }
    const int fd = socket(info->ai_family, info->ai_socktype, info->ai_protocol);
    if (fd < 0 || connect(fd, info->ai_addr, info->ai_addrlen) != 0) {
      freeaddrinfo(info);
      if (fd >= 0) {
        close(fd);
      }
      throw std::runtime_error("teacher connect failed");
    }
    freeaddrinfo(info);
    std::ostringstream request;
    request << "POST " << parsed.path << " HTTP/1.1\r\nHost: " << parsed.host << "\r\nContent-Type: application/json\r\n";
    for (const auto& header : headers) {
      request << header.first << ": " << header.second << "\r\n";
    }
    request << "Content-Length: " << body.size() << "\r\nConnection: close\r\n\r\n" << body;
    const std::string raw = request.str();
    if (send(fd, raw.data(), raw.size(), 0) < 0) {
      close(fd);
      throw std::runtime_error("teacher send failed");
    }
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
    return http_body(response);
  }
};

std::string curl_quote(const std::string& text) {
  std::string out = "\"";
  for (const char ch : text) {
    if (ch == '\\' || ch == '"') {
      out.push_back('\\');
    }
    out.push_back(ch);
  }
  out.push_back('"');
  return out;
}

class CurlHttpsTransport final : public ChatTransport {
 public:
  std::string post(const std::string& url, const std::map<std::string, std::string>& headers,
                   const std::string& body) const override {
    const auto dir = std::filesystem::temp_directory_path() / ("synode-teacher-" + std::to_string(getpid()));
    std::filesystem::create_directories(dir);
    const auto config = dir / "curl.conf";
    const auto payload = dir / "body.json";
    {
      std::ofstream out(payload);
      out << body;
    }
    {
      std::ofstream out(config);
      out << "url = " << curl_quote(url) << '\n';
      out << "request = POST\n";
      out << "silent\nshow-error\nfail\nmax-time = 60\n";
      out << "header = \"Content-Type: application/json\"\n";
      for (const auto& header : headers) {
        out << "header = " << curl_quote(header.first + ": " + header.second) << '\n';
      }
      out << "data-binary = " << curl_quote("@" + payload.string()) << '\n';
    }
    std::filesystem::permissions(config, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
    const std::string command = "curl --config " + config.string();
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
      std::filesystem::remove_all(dir);
      throw std::runtime_error("teacher curl did not start");
    }
    std::string response;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
      response += buffer;
    }
    const int code = pclose(pipe);
    std::filesystem::remove_all(dir);
    if (code != 0) {
      throw std::runtime_error("teacher HTTPS call failed");
    }
    return response;
  }
};

}  // namespace

std::unique_ptr<ChatTransport> ChatTransports::open(const std::string& url) {
  if (url.rfind("https://", 0) == 0) {
    return std::make_unique<CurlHttpsTransport>();
  }
  return std::make_unique<SocketHttpTransport>();
}

}  // namespace pl::softai::synode::cli
