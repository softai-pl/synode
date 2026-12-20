"""Strategy: SYNODE split sample (token, entropy) -> engine features and local/remote label."""

from __future__ import annotations

FEATURE_DIM = 2


def encode(token: int, entropy: float) -> list[float]:
    return [min(token, 1000) / 1000.0, float(entropy)]


def label_local(entropy: float, threshold: float = 0.42) -> float:
    return 1.0 if entropy < threshold else 0.0


FIXTURE = (
    (1, 0.10),
    (2, 0.20),
    (3, 0.90),
    (4, 0.95),
    (5, 0.05),
    (6, 0.80),
)
