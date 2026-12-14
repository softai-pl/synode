#include "pl/softai/synode/cli/endpoint.hpp"

namespace pl::softai::synode::cli {

std::unique_ptr<QuicEndpoint> QuicEndpoint::parse(const std::string& text) {
  constexpr const char* kScheme = "quic://";
  constexpr std::size_t kSchemeLen = 7;
  if (text.rfind(kScheme, 0) != 0 || text.size() <= kSchemeLen || text.find('"') != std::string::npos) {
    return nullptr;
  }
  return std::unique_ptr<QuicEndpoint>(new QuicEndpoint(text));
}

}  // namespace pl::softai::synode::cli
