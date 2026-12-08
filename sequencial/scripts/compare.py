"""Compara saídas do sequencial, MPI/OpenMP, OpenMP GPU e CUDA."""
import argparse
import json
import sys
from pathlib import Path

from fields import compare_fields


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--size", type=int, required=True)
    parser.add_argument("--atol", type=float, default=1e-5)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    try:
        result = compare_fields(args.reference, args.candidate, args.size, args.atol)
        text = json.dumps(result, indent=2, allow_nan=False)
        print(text)
        if args.json:
            args.json.write_text(text + "\n", encoding="utf-8")
        return 0 if result["passed"] else 1
    except (OSError, ValueError) as exc:
        print(f"Erro: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
