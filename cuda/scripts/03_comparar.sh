#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 3 || $# -gt 4 ]]; then
    printf '%s\n' "Uso: $0 N referencia.bin candidato.bin [tolerancia_abs]" >&2
    exit 2
fi

# Preserve caminhos relativos ao diretório de quem chamou o script.
projeto=$(cd "$(dirname "$0")/.." && pwd)
make --no-print-directory -C "$projeto" bin/compare_fields >&2
exec "$projeto/bin/compare_fields" "$@"
