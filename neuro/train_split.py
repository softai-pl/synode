"""Train a SYNODE early-exit head on recorded split samples."""

from __future__ import annotations

import argparse
from pathlib import Path

from engine import NeuroEngine
from split_samples import FEATURE_DIM, encode, read_samples

ROOT = Path(__file__).resolve().parent


def train(epochs: int, out: Path, samples: Path | None = None) -> None:
    rows = read_samples(samples or (ROOT / "samples.csv"))
    engine = NeuroEngine()
    engine.create_relu([FEATURE_DIM, 4, 1], seed=3)
    for _ in range(epochs):
        for token, entropy, label in rows:
            engine.train_bce(encode(token, entropy), label)
    engine.save(out)
    low = engine.forward(encode(1, 0.10))
    high = engine.forward(encode(3, 0.90))
    print(f"local {low:.3f} remote {high:.3f} saved {out}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--epochs", type=int, default=60)
    parser.add_argument("--samples", default=str(ROOT / "samples.csv"))
    args = parser.parse_args()
    train(args.epochs, Path(args.out), Path(args.samples))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
