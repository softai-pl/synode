"""ctypes Bridge to the domain-free neuro-network engine."""

from __future__ import annotations

import ctypes
import os
from pathlib import Path


class EngineError(RuntimeError):
    pass


def load_library() -> ctypes.CDLL:
    here = Path(__file__).resolve()
    pr_root = here.parents[2]
    candidates = []
    env = os.environ.get("NEURO_NETWORK_LIB")
    if env:
        candidates.append(Path(env))
    build = pr_root / "neuro-network" / "build"
    candidates.append(build / "libpl_softai_neuro.dylib")
    candidates.append(build / "libpl_softai_neuro.so")
    for candidate in candidates:
        if candidate.is_file():
            return ctypes.CDLL(str(candidate))
    raise EngineError("libpl_softai_neuro not found; build neuro-network or set NEURO_NETWORK_LIB")


class NeuroEngine:
    def __init__(self) -> None:
        self._lib = load_library()
        lib = self._lib
        lib.pl_softai_neuro_engine_create.argtypes = [
            ctypes.POINTER(ctypes.c_size_t),
            ctypes.c_size_t,
            ctypes.c_uint,
        ]
        lib.pl_softai_neuro_engine_create.restype = ctypes.c_void_p
        lib.pl_softai_neuro_engine_create_relu.argtypes = [
            ctypes.POINTER(ctypes.c_size_t),
            ctypes.c_size_t,
            ctypes.c_uint,
        ]
        lib.pl_softai_neuro_engine_create_relu.restype = ctypes.c_void_p
        lib.pl_softai_neuro_engine_destroy.argtypes = [ctypes.c_void_p]
        lib.pl_softai_neuro_engine_save.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
        lib.pl_softai_neuro_engine_save.restype = ctypes.c_int
        lib.pl_softai_neuro_engine_load.argtypes = [ctypes.c_char_p]
        lib.pl_softai_neuro_engine_load.restype = ctypes.c_void_p
        lib.pl_softai_neuro_engine_forward.argtypes = [
            ctypes.c_void_p,
            ctypes.POINTER(ctypes.c_float),
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_float),
            ctypes.c_size_t,
        ]
        lib.pl_softai_neuro_engine_forward.restype = ctypes.c_int
        lib.pl_softai_neuro_engine_train_bce.argtypes = [
            ctypes.c_void_p,
            ctypes.POINTER(ctypes.c_float),
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_float),
            ctypes.c_size_t,
            ctypes.c_float,
        ]
        lib.pl_softai_neuro_engine_train_bce.restype = ctypes.c_int
        self._handle = None

    def create(self, sizes: list[int], seed: int = 1) -> None:
        buf = (ctypes.c_size_t * len(sizes))(*sizes)
        handle = self._lib.pl_softai_neuro_engine_create(buf, len(sizes), seed)
        if not handle:
            raise EngineError("engine_create failed")
        self._handle = handle

    def create_relu(self, sizes: list[int], seed: int = 1) -> None:
        buf = (ctypes.c_size_t * len(sizes))(*sizes)
        handle = self._lib.pl_softai_neuro_engine_create_relu(buf, len(sizes), seed)
        if not handle:
            raise EngineError("engine_create_relu failed")
        self._handle = handle

    def train_bce(self, features: list[float], target: float, learning_rate: float = 0.3) -> None:
        x = (ctypes.c_float * len(features))(*features)
        t = (ctypes.c_float * 1)(float(target))
        if self._lib.pl_softai_neuro_engine_train_bce(self._handle, x, len(features), t, 1, learning_rate) != 0:
            raise EngineError("engine_train_bce failed")

    def forward(self, features: list[float]) -> float:
        x = (ctypes.c_float * len(features))(*features)
        y = (ctypes.c_float * 1)()
        if self._lib.pl_softai_neuro_engine_forward(self._handle, x, len(features), y, 1) != 0:
            raise EngineError("engine_forward failed")
        return float(y[0])

    def save(self, path: Path) -> None:
        if self._lib.pl_softai_neuro_engine_save(self._handle, str(path).encode("utf-8")) != 0:
            raise EngineError(f"engine_save failed: {path}")

    def load(self, path: Path) -> None:
        handle = self._lib.pl_softai_neuro_engine_load(str(path).encode("utf-8"))
        if not handle:
            raise EngineError(f"engine_load failed: {path}")
        self._handle = handle
