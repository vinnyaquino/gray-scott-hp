#!/usr/bin/env bash

# >>> PREENCHER APÓS CONSULTAR O NPAD <<<
MODULO_CUDA="PREENCHER"
ARCH_GPU="PREENCHER"
MODULO_COMPILADOR="" # Opcional, caso o módulo CUDA exija um compilador específico.

carregar_ambiente_cuda() {
    if [[ $MODULO_CUDA == PREENCHER ]]; then
        printf '%s\n' 'Preencha MODULO_CUDA em scripts/01_compilar.sh.' >&2
        return 2
    fi
    # PaScal Suite, pp. 9–10: carregamento de módulos antes de compilar.
    if [[ -n $MODULO_COMPILADOR ]]; then
        module load "$MODULO_COMPILADOR" || return
    fi
    module load "$MODULO_CUDA"
}

if [[ ${BASH_SOURCE[0]} != "$0" ]]; then
    return 0
fi

set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $ARCH_GPU == PREENCHER ]]; then
    printf '%s\n' 'Preencha ARCH_GPU em scripts/01_compilar.sh.' >&2
    exit 2
fi
carregar_ambiente_cuda
mkdir -p bin
# Aula 05, pp. 26–28: -fopenmp para acesso ao relógio no host.
# Invocação de nvcc e repasse ao compilador host conforme o prompt.
nvcc -O2 -arch="$ARCH_GPU" -Xcompiler=-fopenmp -DGS_OPTIMIZED=0 cuda/gray_scott_cuda.cu -o bin/gray_scott_base
nvcc -O2 -arch="$ARCH_GPU" -Xcompiler=-fopenmp -DGS_OPTIMIZED=1 cuda/gray_scott_cuda.cu -o bin/gray_scott_otimizada
make tools
