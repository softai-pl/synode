"""Strategy: SYNODE split sample (token, entropy) -> engine features and local/remote label."""

from __future__ import annotations

from pathlib import Path

FEATURE_DIM = 2


def encode(token: int, entropy: float) -> list[float]:
    return [min(token, 1000) / 1000.0, float(entropy)]


def label_local(entropy: float, threshold: float = 0.42) -> float:
    return 1.0 if entropy < threshold else 0.0


def read_samples(path: Path) -> list[tuple[int, float, float]]:
    rows: list[tuple[int, float, float]] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or line.startswith("token,"):
            continue
        token, entropy, label = line.split(",")
        rows.append((int(token), float(entropy), float(label)))
    if not rows:
        raise ValueError(f"no samples in {path}")
    return rows
