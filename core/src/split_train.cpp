#include "pl/softai/synode/core/split_train.hpp"

namespace pl::softai::synode::core {
namespace {

class Route final : public ExitVisitor {
 public:
  Route(ExampleSink& local, ExampleSink& remote, Sample sample)
      : local_(local), remote_(remote), sample_(sample) {}

  void on_local(const LocalToken&) override { local_.take(sample_); }
  void on_remote(const RemoteFrame&) override { remote_.take(sample_); }

 private:
  ExampleSink& local_;
  ExampleSink& remote_;
  Sample sample_;
};

}  // namespace

void LocalHead::take(const Sample& sample) { tokens_.push_back(sample.token); }
std::vector<std::uint32_t> LocalHead::tokens() const { return tokens_; }

void RemotePath::take(const Sample& sample) { tokens_.push_back(sample.token); }
std::vector<std::uint32_t> RemotePath::tokens() const { return tokens_; }

void SplitAssignment::assign(const Sample& sample, const ExitPolicy& exit, ExampleSink& local,
                             ExampleSink& remote) const {
  pl::softai::synode::protocol::Frame remote_frame;
  const auto decision = exit.decide(sample.entropy, sample.token, remote_frame);
  Route route(local, remote, sample);
  decision->accept(route);
}

}  // namespace pl::softai::synode::core
