"""Campos do grupo: U seguido de V, float32 little-endian, sem cabecalho."""
from pathlib import Path

import numpy as np


def load_fields(path, size):
    path = Path(path)
    if size < 1 or path.stat().st_size != 2 * size * size * 4:
        raise ValueError(f"{path}: tamanho incompatível com duas matrizes {size}x{size}")
    fields = np.fromfile(path, dtype="<f4").reshape(2, size, size)
    if not np.isfinite(fields).all():
        raise ValueError(f"{path}: contém NaN ou infinito")
    return fields


def compare_fields(reference, candidate, size, atol=1e-5):
    if not np.isfinite(atol) or atol < 0:
        raise ValueError("tolerância deve ser finita e não negativa")
    ref = load_fields(reference, size).astype(np.float64)
    got = load_fields(candidate, size).astype(np.float64)
    result = {}
    for index, name in enumerate(("U", "V")):
        delta = np.abs(got[index] - ref[index])
        error = float(delta.max())
        norm = float(np.abs(ref[index]).max())
        result[name] = {
            "max_abs": error,
            "relative_inf": error / norm if norm else (0.0 if not error else None),
            "rms": float(np.sqrt(np.mean(delta * delta))),
            "passed": error <= atol,
        }
    result["passed"] = all(result[name]["passed"] for name in ("U", "V"))
    return result
