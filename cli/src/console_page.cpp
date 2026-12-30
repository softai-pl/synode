#include "console_page.hpp"

namespace pl::softai::synode::cli {

const char* console_page() {
  return R"HTML(<!DOCTYPE html>
<html lang="pl">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>SYNODE — konsola operatora</title>
  <link rel="stylesheet" href="/console.css">
</head>
<body>
  <header>
    <p class="brand">SoftAI SYNODE</p>
    <h1>Konsola węzła</h1>
    <p class="lead" id="lead">Status sesji, lokalny krok i decyzja early-exit.</p>
  </header>
  <main>
    <section class="board">
      <p class="kicker">Status</p>
      <dl id="status"></dl>
      <p class="error" id="error" hidden></p>
    </section>
    <form id="ops-form">
      <label>Token <input name="token" id="token" value="11"></label>
      <label>Entropia <input name="entropy" id="entropy" value="0.10"></label>
      <label>Endpoint <input name="core-endpoint" id="endpoint" value="quic://core.softai.internal:4433"></label>
      <label>Mesh
        <select name="mesh" id="mesh">
          <option value="peer">peer</option>
          <option value="idle">idle</option>
        </select>
      </label>
      <label>Connector
        <select name="connector" id="connector">
          <option value="loopback">loopback</option>
          <option value="google">google</option>
          <option value="anthropic">anthropic</option>
          <option value="vllm">vllm</option>
        </select>
      </label>
      <div class="actions">
        <button type="button" id="init-btn">Init</button>
        <button type="button" id="step-btn">Zapisz krok</button>
        <button type="submit" id="up-btn">Up</button>
      </div>
    </form>
    <section class="board admin">
      <p class="kicker">Administracja węzła</p>
      <dl>
        <dt>mesh</dt><dd>peer, idle</dd>
        <dt>connectors</dt><dd>loopback, google, anthropic, vllm</dd>
        <dt>google / anthropic / vllm</dt><dd>sdk is not linked</dd>
        <dt>daemon</dt><dd id="admin-daemon">not running</dd>
        <dt>quic</dt><dd id="admin-quic">simulated-quic</dd>
      </dl>
    </section>
    <section class="board">
      <p class="kicker">Uczenie węzła</p>
      <pre id="align"></pre>
      <form id="teach-form">
        <label>Dokumentacja <input name="docs" id="docs" placeholder="docs/modules.md"></label>
        <label>ITSM <input name="itsm" id="itsm" value="jira"></label>
        <label>Notatka <input name="note" id="note" placeholder="czego brakuje w dokumentacji albo w statusie"></label>
        <label>Etykieta <input name="label" id="label" value="0.3"></label>
        <div class="actions">
          <button type="button" id="align-btn">Porównaj z dokumentacją</button>
          <button type="submit" id="teach-btn">Naucz neuro</button>
        </div>
      </form>
    </section>
  </main>
  <script src="/console.js"></script>
</body>
</html>
)HTML";
}

const char* console_css() {
  return R"CSS(:root {
  --ink: #07151c;
  --paper: #e7f3f1;
  --panel: #f4fffd;
  --line: #b7d4cf;
  --teal: #0f766e;
  --muted: #4b6763;
  --bad: #9f1239;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  min-height: 100vh;
  color: var(--ink);
  font: 16px/1.45 "Avenir Next", "Segoe UI", sans-serif;
  background:
    radial-gradient(circle at top right, #b7ece4 0, transparent 34%),
    linear-gradient(180deg, #d5eeea, var(--paper));
}
header, main { width: min(920px, calc(100% - 32px)); margin: 0 auto; }
header { padding: 48px 0 24px; }
.brand {
  margin: 0;
  letter-spacing: 0.16em;
  text-transform: uppercase;
  font-size: 12px;
  color: var(--teal);
}
h1 { margin: 8px 0; font-size: clamp(32px, 6vw, 56px); font-weight: 650; }
.lead, .kicker { color: var(--muted); }
.lead { margin: 0; }
main { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; padding-bottom: 48px; }
.admin { grid-column: 1 / -1; }
.board, form {
  background: var(--panel);
  border: 1px solid var(--line);
  border-radius: 18px;
  padding: 20px;
}
.kicker { margin: 0 0 12px; font-size: 12px; letter-spacing: 0.12em; text-transform: uppercase; }
dl { margin: 0; display: grid; grid-template-columns: 1fr auto; gap: 8px 16px; }
dt { color: var(--muted); }
dd { margin: 0; font-variant-numeric: tabular-nums; overflow-wrap: anywhere; }
label { display: grid; gap: 6px; margin-bottom: 12px; font-size: 13px; color: var(--muted); }
input, select {
  width: 100%;
  border: 1px solid var(--line);
  border-radius: 10px;
  padding: 10px 12px;
  font: 14px ui-sans-serif, system-ui, sans-serif;
  background: #fff;
}
.actions { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; }
button {
  border: 0;
  border-radius: 999px;
  padding: 12px 10px;
  background: var(--ink);
  color: var(--paper);
  cursor: pointer;
}
button:disabled { opacity: 0.55; cursor: wait; }
.error { color: var(--bad); }
pre { white-space: pre-wrap; margin: 12px 0; font: 13px/1.4 ui-monospace, monospace; }
@media (max-width: 760px) {
  main, .actions { grid-template-columns: 1fr; }
  header { padding-top: 28px; }
}
)CSS";
}

const char* console_js() {
  return R"JS(const status = document.getElementById("status");
const error = document.getElementById("error");
const form = document.getElementById("ops-form");

function showError(message) {
  error.hidden = !message;
  error.textContent = message || "";
}

function render(text) {
  status.replaceChildren();
  for (const line of text.trim().split("\n")) {
    const split = line.indexOf(": ");
    if (split < 0) continue;
    const dt = document.createElement("dt");
    const dd = document.createElement("dd");
    dt.textContent = line.slice(0, split);
    dd.textContent = line.slice(split + 2);
    status.append(dt, dd);
  }
}

async function loadStatus() {
  const response = await fetch("/api/status");
  const payload = await response.json();
  if (payload.error) {
    showError(payload.error);
    return;
  }
  showError("");
  render(payload.status || "");
  const daemon = document.getElementById("admin-daemon");
  const quic = document.getElementById("admin-quic");
  const running = (payload.status || "").includes("daemon: running");
  if (daemon) {
    daemon.textContent = running ? "running" : "not running";
  }
  const lead = document.getElementById("lead");
  if (lead) {
    lead.textContent = running
      ? "Status sesji, lokalny krok i decyzja early-exit. Daemon działa na loopback UDP."
      : "Status sesji, lokalny krok i decyzja early-exit. Daemon nie działa.";
  }
  if (quic) {
    quic.textContent = (payload.status || "").includes("transport: udp-quic") ? "udp-quic" : "simulated-quic";
  }
}

async function post(path, fields) {
  showError("");
  const body = new URLSearchParams(fields);
  const response = await fetch(path, {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body,
  });
  const payload = await response.json();
  await loadStatus();
  if (payload.error) {
    showError(payload.error);
  }
}

document.getElementById("init-btn").addEventListener("click", () => post("/api/init", { profile: "enterprise" }));
document.getElementById("step-btn").addEventListener("click", () => post("/api/step", {
  token: document.getElementById("token").value,
  entropy: document.getElementById("entropy").value,
}));
form.addEventListener("submit", (event) => {
  event.preventDefault();
  post("/api/up", {
    "core-endpoint": document.getElementById("endpoint").value,
    mesh: document.getElementById("mesh").value,
    connector: document.getElementById("connector").value,
  });
});

async function loadAlign() {
  const response = await fetch("/api/align");
  const payload = await response.json();
  const board = document.getElementById("align");
  if (board) {
    board.textContent = payload.error || payload.align || "";
  }
}

document.getElementById("align-btn").addEventListener("click", loadAlign);
document.getElementById("teach-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const body = new URLSearchParams({
    docs: document.getElementById("docs").value,
    itsm: document.getElementById("itsm").value,
    note: document.getElementById("note").value,
    label: document.getElementById("label").value,
  });
  const response = await fetch("/api/teach", {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body,
  });
  const payload = await response.json();
  const board = document.getElementById("align");
  if (board) {
    board.textContent = payload.error || payload.align || "";
  }
});

loadStatus();
loadAlign();
)JS";
}

}  // namespace pl::softai::synode::cli
