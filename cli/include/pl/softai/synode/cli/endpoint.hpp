#pragma once

#include <memory>
#include <string>

namespace pl::softai::synode::cli {

// The only endpoint type in this skeleton. Another scheme is a new class, not a branch in `up`.
class QuicEndpoint {
 public:
  static std::unique_ptr<QuicEndpoint> parse(const std::string& text);
  const std::string& text() const { return text_; }

 private:
  explicit QuicEndpoint(std::string text) : text_(std::move(text)) {}
  std::string text_;
};

}  // namespace pl::softai::synode::cli
