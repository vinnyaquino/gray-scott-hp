#!/usr/bin/env bash
# Comparacao pedida no prompt. Caminhos de entrada relativos ao diretorio atual.
set -euo pipefail
if [[ $# != 4 ]]; then
    printf 'Uso: bash %s N referencia.bin candidato.bin tolerancia_absoluta\n' "$0" >&2
    exit 2
fi
raiz=$(cd "$(dirname "$0")/.." && pwd)
exec "$raiz/bin/compare_fields" "$@"
