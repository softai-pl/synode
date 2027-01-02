# SoftAI SYNODE
**Synaptic Neural Orchestration & Distributed Edge**  
*Enterprise Independent AI Node — Hybrid Edge-Core Inference & Agent-to-Agent Mesh*

## Keywords

SoftAI, SYNODE, synaptic, edge AI, edge computing, węzeł brzegowy, on-device AI, lokalna inferencja, sovereign AI, speculative decoding, dekodowanie spekulatywne, early-exit, tree speculation, QUIC, UDP, binary protocol, protokół binarny, FlatBuffers, machine dialect, agent mesh, siatka agentów, peer-to-peer, P2P, hybrid inference, GPU offload, KV cache, prefill, user twin, VIP proxy, distributed edge, C++, cpp, neural orchestration, WAN latency, local LLM.

---

## Repository status

This tree contains `protocol/` (in-process `simulated-quic`, plus a separate loopback UDP datagram), `cli/`, `core/` (speculative tree, KV prefill, early-exit, CPU split assignment), `vip-agent/` (twin, idle graph, RTT scheduler), `mesh/` (direct exchange and a sealed exchange with a stand-in mask and an AES-256-GCM seal), `connectors/` (loopback adapter; Google, Anthropic, and vLLM types are registered and their SDKs are not linked; `synode up` calls one of them after a remote exit), `scripts/install.sh`, and `docs/modules.md`. `synode daemon` listens on loopback UDP and echoes frames. When that process is alive, `synode up` uses `udp-quic` to that daemon; otherwise it uses `simulated-quic` and does not open a socket. `status` reports `daemon: running` only while the recorded pid is alive. `synode align` compares `docs/modules.md` with the workspace status, reports silent documented components, and drafts ticket lines. The console shows that report, asks the role agents, records a lesson from the operator or from `janusz`, `grok`, `claude`, `openai`, or `antigravity`, writes that lesson to `.synode/learn.sqlite`, and retrains the alignment head from the stored lessons. Weight bytes stay in `.synode/align.weights`. External teachers stay unlinked until a token is set. There is no QUIC library and no CUDA build.

`main`, `master`, and `develop` already contain `protocol/`, `cli/`, `core/`, `vip-agent/`, `mesh/`, `connectors/`, `docs/modules.md`, and `scripts/install.sh`. `flatc` compiles `protocol/schema/synaptic.fbs` into the FlatBuffers codec. `AesGcmSeal` seals a mesh payload with AES-256-GCM. Still only a goal: a CUDA translation unit and a QUIC library. `core/` is C++17 and does not compile CUDA. `protocol/` does not include `cli/`, `core/`, `vip-agent/`, `mesh/`, or `connectors/`. `NeuroHead` loads a trained `libpl_softai_neuro` checkpoint and uses that score for the local/remote decision. `synode up` opens `NeuroHead` when `SYNODE_NEURO_WEIGHTS` or `.synode/split.weights` exists, otherwise it uses the profile entropy threshold. The token and entropy come from `.synode/step.toml` when that file records a local step, otherwise from a speculative draft of the current root token. `synode step` writes that file, and `synode up` persists the step it actually decided. After a remote exit, `synode up` sends the speculative frame through the connector catalog (`loopback` by default, or `--connector`) and records the reply.

---

## Overview

**SoftAI SYNODE** is a distributed cognitive runtime and desktop AI node designed to solve two fundamental bottlenecks in modern AI infrastructure: massive datacenter GPU consumption and high-latency, token-bloated text communication between autonomous agents.

Instead of treating the user's machine as a thin client sending verbose JSON payloads over HTTP, SYNODE transforms the local workstation into an active **Sovereign Edge Compute Node (VIP Proxy)**. It learns the user's context locally, offloads compute from central datacenter models (e.g., Google, Anthropic, or self-hosted foundation clusters) using hybrid inference techniques, and communicates across the network using a dense, binary machine-to-machine protocol.

---

## Core Architecture

```text
+-------------------------------------------------------------------+
|                        USER WORKSTATION                           |
|  +-------------------------------------------------------------+  |
|  |                    SoftAI SYNODE (VIP)                      |  |
|  |                                                             |  |
|  |   [1. Local User Twin]        [2. Hybrid Compute Engine]    |  |
|  |   - Continual LoRA/RAG        - Local Prefill & KV-Compress |  |
|  |   - Intent Distillation       - Early-Exit & Tree Drafts    |  |
|  |                                                             |  |
|  |   [3. Synaptic Binary Protocol (QUIC / FlatBuffers)]        |  |
|  +------------------------------+------------------------------+  |
+---------------------------------|---------------------------------+
                                  |
                    Compressed Latent Tensors,
                    Speculative Trees & Opcodes
                                  |
                   +--------------+--------------+
                   |                             |
                   v                             v
+---------------------------------+   +-------------------------------+
|    DATACENTER CORE CLUSTER      |   |     SYNODE P2P AGENT MESH     |
| (Foundation Models / Verifier)  |   |  (Peer VIP Nodes / Services)  |
| - Parallel Tree Verification    |   | - Direct Knowledge Exchange   |
| - Deep Reasoning (System 2)     |   | - Sub-task Delegation         |
+---------------------------------+   +-------------------------------+
```

### 1. Hybrid Edge-Core GPU Offloading
SYNODE splits model execution between the user's local GPU and central datacenter clusters while compensating for WAN latency:
* **Local Prefill & KV-Cache Compression:** Local documents, codebases, and session history are processed on the user's GPU and projected into a compact latent representation (quantized FP8/INT4 tensors) before hitting the network.
* **Dynamic Early-Exit (System 1 vs. System 2):** Routine, low-entropy tokens (boilerplate syntax, predictable completions) are resolved directly by early model heads on the local GPU with zero WAN round-trip. High-entropy reasoning steps are routed to the datacenter core.
* **WAN-Tolerant Tree Speculative Decoding:** The local GPU generates a branching tree of candidate token continuations. Only lightweight token IDs and compressed state deltas traverse the WAN; the datacenter foundation model verifies the entire tree in a single parallel forward pass.

### 2. Local User Twin & VIP Orchestration
* **On-Device Continual Learning:** Adapts to the user's terminology, workflows, and preferences via lightweight local adapters and vector graphs updated during GPU idle cycles.
* **Privacy-by-Architecture:** Raw user data remains on local storage. External servers and peer agents receive only distilled intent vectors and task opcodes.
* **Latency-Aware Scheduler:** Continuously monitors WAN RTT and jitter, dynamically adjusting Early-Exit confidence thresholds and speculative tree depth to maintain real-time responsiveness.

### 3. Synaptic Protocol ("Machine Dialect")
Agents do not communicate in verbose human prose. All traffic between SYNODE instances, foundation model endpoints, and external specialized agents uses a binary, schema-driven transport over **QUIC / UDP**:
* **Payload Efficiency:** Replaces multi-kilobyte natural language prompts with compact intent embeddings, semantic opcodes, and quantized activation slices sized to fit within standard MTU bounds.
* **Human-Edge Translation:** Natural language exists strictly at the user interface boundary.

### 4. Decentralized Agent-to-Agent Mesh
SYNODE nodes form a peer-to-peer mesh capable of direct capability discovery, knowledge exchange, and sub-task delegation without routing every interaction through a central cloud orchestrator.

---

## Repository Structure

```text
softai-synode/
├── core/                   # C++/CUDA hybrid inference runtime, Early-Exit & Tree Speculation
├── protocol/               # Synaptic binary protocol definitions (FlatBuffers / QUIC transport)
├── vip-agent/              # Local user profile twin, intent distiller & latency-aware router
├── mesh/                   # P2P agent discovery, peer verification & knowledge exchange
├── connectors/             # Adapters for datacenter endpoints (Google, Anthropic, vLLM/Custom)
├── cli/                    # Command-line interface (`synode`)
└── docs/                   # Architecture specs, RFCs & benchmarks
```

## Quick Start

### Prerequisites

- OS: Linux (Ubuntu 22.04+ / Arch / Fedora), Windows 11 (WSL2), or macOS (Apple Silicon)
- Hardware: NVIDIA GPU (CUDA 12.x+, 8 GB+ VRAM recommended) or Apple Metal
- Network: Outbound UDP access for QUIC transport

### Installation

```bash
git clone https://github.com/softai-pl/synode.git
cd synode
./scripts/install.sh
```

`scripts/install.sh` runs `cmake -S . -B build`, `cmake --build build`, and `ctest`. The build needs `flatc` and OpenSSL already installed. It does not download CUDA, FlatBuffers, OpenSSL, or a QUIC library. Windows stays on WSL2.

### Basic Usage

Initialize the local hardware profiler and user twin workspace:

```bash
synode init --profile enterprise
```

Record the core endpoint, mesh strategy, and an in-process QUIC handshake (`simulated-quic`, no UDP socket):

```bash
synode up --core-endpoint quic://core.softai.internal:4433 --mesh peer
```

Start the loopback UDP daemon, then record the session. With the daemon alive, `up` uses `udp-quic`:

```bash
synode daemon --workspace . --listen 127.0.0.1:7433
synode up --core-endpoint quic://core.softai.internal:4433 --mesh peer
synode status
```

Open the local operator console on loopback:

```bash
synode console --workspace . --listen 127.0.0.1:7474
```

### Configuration (`synode.toml`)

```toml
[node]
id = "node-workstation-01"
mode = "vip-hybrid"

[compute.local]
device = "cuda:0"
max_vram_fraction = 0.75
quantization = "fp8"
early_exit_entropy_threshold = 0.42
speculative_tree_depth = 5

[network.transport]
protocol = "quic"
target_mtu = 1350
adaptive_latency_routing = true
```

Mesh participation is a strategy passed to `synode up` (`--mesh peer` or `--mesh idle`), recorded in `.synode/session.toml`. It is not a boolean in this file.

`device` is written by the hardware probe at `synode init`: `cpu`, `metal`, or `cuda:0`, whichever the catalog finds first. The `cuda:0` line above is the key in this example, not a claim that the probe always selects CUDA.

## Roadmap

- [x] Architecture specification & Synaptic binary framing design
- [ ] Phase 1: QUIC transport layer + Tree Speculative Decoding PoC over simulated WAN latency
- [ ] Phase 2: Split-aware model checkpoint training with integrated Early-Exit heads. `neuro/train_split.py` trains a local head on recorded split samples through `libpl_softai_neuro`; `NeuroHead` reads that checkpoint. No production checkpoint is shipped.
- [ ] Phase 3: Local User Twin continual LoRA/graph background updater
- [ ] Phase 4: Encrypted P2P Agent-to-Agent mesh & enterprise policy governance

## License

Copyright © 2026 SoftAI. All rights reserved.

See [LICENSE](LICENSE). Testing and personal use are free. Commercial production requires a paid license.
