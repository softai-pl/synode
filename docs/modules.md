# Module map

Who depends on whom. Entropy thresholds, tree depth, and RTT are profile data or a figure from one test run. This file does not set a production limit for any of them.

## In this tree

- `protocol/` — SYND frame codec, FlatBuffers codec compiled from `protocol/schema/synaptic.fbs` by `flatc`, opcode catalog, `simulated-quic`, a loopback UDP datagram type (`udp-quic`), and a loopback UDP daemon that echoes frames. Also an MTU gate that sits beside the codec. Depends on nothing else in the repo.
- `cli/` — operator commands and the human text from `synode status`. Links `protocol`, `mesh`, `core`, and `connectors`. Does not link a CUDA toolkit. `synode init` asks a device catalog (`cpu`, `metal`, `cuda:0`) and writes the chosen name into `synode.toml`. After a remote exit, `synode up` sends the speculative frame through one catalog adapter (`loopback` unless `--connector` names another) and records the reply in `session.toml`. `synode console` serves those same commands on loopback HTTP. `synode daemon` writes `.synode/daemon.toml`; `up` and `status` treat the daemon as running only while that pid is alive. `synode align` compares this map with the workspace status. A lesson can come from the operator or from a registered teacher (`janusz`, `grok`, `claude`, `openai`, `antigravity`); an external teacher stays unlinked until a token is set. Lessons and checkpoint paths go to `.synode/learn.sqlite`.
- `core/` — speculative tree, KV prefill, early-exit, and a CPU split-assignment sketch. Links `protocol`. Does not link `cli`. Early-exit and the tree drafter take numbers as arguments; they do not open the session file.
- `vip-agent/` — local twin, an idle graph updater, and an RTT scheduler. Links `protocol`. The idle updater is not called from `synode up`. The intent payload is token ids or an update count, not a sentence and not a filesystem path.
- `mesh/` — peer and idle strategies, a direct exchange of two peers, and a sealed exchange (policy, then a seal, then the direct exchange). `MaskSeal` is a stand-in mask. `AesGcmSeal` is AES-256-GCM and needs a 32-byte key from the caller. Links `protocol` and OpenSSL. The CLI only registers the mesh factories.
- `connectors/` — adapter catalog. Loopback echoes a frame. Google, Anthropic, and vLLM types are registered and their SDKs are not linked.
- `scripts/install.sh` — runs CMake configure, build, and `ctest`. The build invokes `flatc` and links OpenSSL. The installer does not fetch CUDA, FlatBuffers, OpenSSL, or a QUIC library.
- `docs/` — this map.

## Not in this tree

- A QUIC library, certificates, or a route to `core.softai.internal`
- CUDA translation units and a Metal framework link
- A QUIC daemon on `core.softai.internal`
- An enterprise policy engine beyond the path check on a payload

## Dependency direction

`protocol/` does not include `cli/`, `core/`, `vip-agent/`, `mesh/`, or `connectors/`.

`core/`, `vip-agent/`, `mesh/`, and `connectors/` may include `protocol/`.

`cli/` may include `protocol/`, `mesh/`, `core/`, and `connectors/`.

`core/` does not include `cli/`. The scheduler lives in `vip-agent/` and passes numbers into `core/` strategies; those strategies do not read `vip-agent/` back.
