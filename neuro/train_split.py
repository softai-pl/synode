"""Train a SYNODE early-exit head on split samples."""

from __future__ import annotations

import argparse
from pathlib import Path

from engine import NeuroEngine
from split_samples import FEATURE_DIM, FIXTURE, encode, label_local


def train(epochs: int, out: Path) -> None:
    engine = NeuroEngine()
    engine.create([FEATURE_DIM, 4, 1], seed=3)
    for _ in range(epochs):
        for token, entropy in FIXTURE:
            engine.train_bce(encode(token, entropy), label_local(entropy))
    engine.save(out)
    low = engine.forward(encode(1, 0.10))
    high = engine.forward(encode(3, 0.90))
    print(f"local {low:.3f} remote {high:.3f} saved {out}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--epochs", type=int, default=60)
    args = parser.parse_args()
    train(args.epochs, Path(args.out))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
