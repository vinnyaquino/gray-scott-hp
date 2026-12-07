#!/usr/bin/env bash
# >>> PREENCHER APOS CONSULTAR O NPAD <<<
MODULO_COMPILADOR="PREENCHER"  # Vazio somente se o ambiente ja estiver carregado.
CARREGAR_MODULO=(PREENCHER)   # Comando confirmado pelo NPAD; fora dos PDFs.
COMPILADOR="PREENCHER"       # Executavel C com suporte a OpenMP GPU.
FLAGS_OFFLOAD=(PREENCHER)     # Escolher UMA familia da Aula 11, p. 26.
COMPILADOR_CPU="gcc"         # Aula 05, pp. 26-28; ajustar se necessario.
FLAGS_CPU=(-O2)              # Aula 02, p. 18.
FLAGS_COMUNS=(-O2)

carregar_compilador() {
    if [[ $MODULO_COMPILADOR == PREENCHER ]]; then
        printf 'Preencha MODULO_COMPILADOR em 01_compilar.sh.\n' >&2
        return 2
    fi
    if [[ -n $MODULO_COMPILADOR ]]; then
        if [[ ${CARREGAR_MODULO[*]} == *PREENCHER* ]]; then
            printf 'Preencha CARREGAR_MODULO com o comando confirmado pelo NPAD.\n' >&2
            return 2
        fi
        "${CARREGAR_MODULO[@]}" "$MODULO_COMPILADOR" || return
    fi
}

# Permite que o job reutilize somente o carregamento do ambiente.
if [[ ${BASH_SOURCE[0]} != "$0" ]]; then
    return 0
fi
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $COMPILADOR == PREENCHER || ${FLAGS_OFFLOAD[*]} == *PREENCHER* || ${#FLAGS_OFFLOAD[@]} == 0 ]]; then
    printf 'Preencha COMPILADOR e FLAGS_OFFLOAD em scripts_omp_gpu/01_compilar.sh.\n' >&2
    exit 2
fi
carregar_compilador
mkdir -p bin
# Um fonte/binario com os modos base e otimizada: mesma formula e mesmas flags.
"$COMPILADOR" "${FLAGS_COMUNS[@]}" "${FLAGS_OFFLOAD[@]}" omp_gpu/gray_scott_omp_gpu.c -o bin/gray_scott_omp_gpu
"$COMPILADOR_CPU" "${FLAGS_CPU[@]}" tools/ref_seq.c -o bin/ref_seq
"$COMPILADOR_CPU" "${FLAGS_CPU[@]}" tools/compare_fields.c -o bin/compare_fields
printf 'Compilados: modos base/otimizada, referencia auxiliar e comparador.\n'
