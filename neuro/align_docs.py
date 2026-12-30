"""Train a SYNODE head that scores workspace status against module documentation."""

from __future__ import annotations

import argparse
from pathlib import Path

from engine import NeuroEngine

ALIGN_DIM = 4


def encode(docs: str, runtime: str) -> list[float]:
    docs_l = (docs or "").lower()
    run_l = (runtime or "").lower()
    names = ("daemon", "console", "protocol", "mesh", "connectors")
    documented = [name for name in names if name in docs_l]
    seen = [name for name in documented if name in run_l]
    silent = len(documented) - len(seen)
    return [
        0.0 if docs_l.strip() else 1.0,
        silent / max(1, len(documented)),
        len(seen) / max(1, len(documented)),
        1.0 if "not running" in run_l else 0.0,
    ]


def samples() -> list[tuple[str, str, float]]:
    docs = "synode daemon, console, protocol, mesh, connectors"
    return [
        (docs, "daemon console protocol mesh connectors running", 1.0),
        (docs, "daemon: not running\nsession: recorded", 0.2),
        ("", "daemon: running", 0.0),
    ]


def extra_samples(path: Path) -> list[tuple[str, str, float]]:
    rows: list[tuple[str, str, float]] = []
    if path is None or not path.is_file():
        return rows
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        label, docs, runtime = line.split("\t", 2)
        rows.append((docs, runtime, float(label)))
    return rows


def train(epochs: int, out: Path, extra: Path | None = None) -> None:
    engine = NeuroEngine()
    engine.create_relu([ALIGN_DIM, 6, 1], seed=5)
    rows = samples() + extra_samples(extra)
    for _ in range(epochs):
        for docs, runtime, label in rows:
            engine.train_bce(encode(docs, runtime), label)
    engine.save(out)
    aligned = engine.forward(encode(*rows[0][:2]))
    idle = engine.forward(encode(*rows[1][:2]))
    print(f"aligned {aligned:.3f} idle {idle:.3f} saved {out}")


def score(weights: Path, docs: str, runtime: str) -> float:
    engine = NeuroEngine()
    engine.load(weights)
    return float(engine.forward(encode(docs, runtime)))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--epochs", type=int, default=120)
    parser.add_argument("--extra")
    parser.add_argument("--docs")
    parser.add_argument("--runtime")
    parser.add_argument("--score", action="store_true")
    args = parser.parse_args()
    if args.score:
        docs = Path(args.docs).read_text(encoding="utf-8") if args.docs else ""
        runtime = args.runtime or ""
        print(f"{score(Path(args.out), docs, runtime):.4f}")
        return 0
    extra = Path(args.extra) if args.extra else None
    train(args.epochs, Path(args.out), extra)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
