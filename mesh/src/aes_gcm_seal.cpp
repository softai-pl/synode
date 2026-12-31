#include "pl/softai/synode/mesh/sealed.hpp"

#include <openssl/evp.h>
#include <openssl/rand.h>

#include <stdexcept>
#include <vector>

namespace pl::softai::synode::mesh {
namespace {

constexpr std::size_t kKeyBytes = 32;
constexpr std::size_t kNonceBytes = 12;
constexpr std::size_t kTagBytes = 16;

}  // namespace

AesGcmSeal::AesGcmSeal(std::vector<std::uint8_t> key) : key_(std::move(key)) {
  if (key_.size() != kKeyBytes) {
    throw std::runtime_error("AES-GCM seal needs a 32-byte key");
  }
}

pl::softai::synode::protocol::Frame AesGcmSeal::close(const pl::softai::synode::protocol::Frame& plain) const {
  pl::softai::synode::protocol::Frame out = plain;
  std::vector<std::uint8_t> nonce(kNonceBytes);
  if (RAND_bytes(nonce.data(), static_cast<int>(nonce.size())) != 1) {
    throw std::runtime_error("AES-GCM nonce failed");
  }
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  if (ctx == nullptr) {
    throw std::runtime_error("AES-GCM context failed");
  }
  std::vector<std::uint8_t> cipher(plain.payload.size());
  int written = 0;
  int total = 0;
  std::vector<std::uint8_t> tag(kTagBytes);
  const bool ok = EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
                  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(nonce.size()), nullptr) == 1 &&
                  EVP_EncryptInit_ex(ctx, nullptr, nullptr, key_.data(), nonce.data()) == 1 &&
                  EVP_EncryptUpdate(ctx, cipher.data(), &written, plain.payload.data(),
                                    static_cast<int>(plain.payload.size())) == 1;
  total = written;
  const bool finished = ok && EVP_EncryptFinal_ex(ctx, cipher.data() + total, &written) == 1 &&
                        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, static_cast<int>(tag.size()), tag.data()) == 1;
  EVP_CIPHER_CTX_free(ctx);
  if (!finished) {
    throw std::runtime_error("AES-GCM seal failed");
  }
  total += written;
  cipher.resize(static_cast<std::size_t>(total));
  out.payload.clear();
  out.payload.insert(out.payload.end(), nonce.begin(), nonce.end());
  out.payload.insert(out.payload.end(), cipher.begin(), cipher.end());
  out.payload.insert(out.payload.end(), tag.begin(), tag.end());
  return out;
}

pl::softai::synode::protocol::Frame AesGcmSeal::open(const pl::softai::synode::protocol::Frame& closed) const {
  if (closed.payload.size() < kNonceBytes + kTagBytes) {
    throw std::runtime_error("AES-GCM payload is shorter than nonce and tag");
  }
  const auto* nonce = closed.payload.data();
  const auto* tag = closed.payload.data() + closed.payload.size() - kTagBytes;
  const auto* cipher = closed.payload.data() + kNonceBytes;
  const int cipher_len = static_cast<int>(closed.payload.size() - kNonceBytes - kTagBytes);
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  if (ctx == nullptr) {
    throw std::runtime_error("AES-GCM context failed");
  }
  std::vector<std::uint8_t> plain(static_cast<std::size_t>(cipher_len));
  int written = 0;
  int total = 0;
  const bool started = EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
                       EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(kNonceBytes), nullptr) == 1 &&
                       EVP_DecryptInit_ex(ctx, nullptr, nullptr, key_.data(), nonce) == 1 &&
                       EVP_DecryptUpdate(ctx, plain.data(), &written, cipher, cipher_len) == 1;
  total = written;
  const bool tagged = started &&
                      EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, static_cast<int>(kTagBytes),
                                          const_cast<std::uint8_t*>(tag)) == 1;
  const bool finished = tagged && EVP_DecryptFinal_ex(ctx, plain.data() + total, &written) == 1;
  EVP_CIPHER_CTX_free(ctx);
  if (!finished) {
    throw std::runtime_error("AES-GCM open failed");
  }
  total += written;
  plain.resize(static_cast<std::size_t>(total));
  pl::softai::synode::protocol::Frame out = closed;
  out.payload = std::move(plain);
  return out;
}

}  // namespace pl::softai::synode::mesh
