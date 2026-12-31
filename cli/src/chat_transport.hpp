#pragma once

#include <map>
#include <memory>
#include <string>

namespace pl::softai::synode::cli {

// Bridge: chat teachers POST JSON; HTTP and HTTPS stay behind one transport.
class ChatTransport {
 public:
  virtual ~ChatTransport() = default;
  virtual std::string post(const std::string& url, const std::map<std::string, std::string>& headers,
                           const std::string& body) const = 0;
};

class ChatTransports {
 public:
  static std::unique_ptr<ChatTransport> open(const std::string& url);
};

}  // namespace pl::softai::synode::cli
