#!/usr/bin/env bash
set -u

# >>> PREENCHER APÓS CONSULTAR O NPAD <<<
# Opções de consulta Slurm confirmadas no NPAD, separadas como itens Bash.
CONSULTA_PARTICOES_GPU=("PREENCHER")

# PaScal Suite, p. 9: consulta somente leitura da lista de módulos.
if type module >/dev/null 2>&1; then
    module available 2>&1 | grep -Ei 'cuda|gcc|gnu|nvhpc' || true
else
    printf '%s\n' 'Comando module indisponível neste shell.'
fi

if [[ ${CONSULTA_PARTICOES_GPU[0]} != PREENCHER ]]; then
    "${CONSULTA_PARTICOES_GPU[@]}" || true
else
    printf '%s\n' 'Preencha CONSULTA_PARTICOES_GPU com o comando de consulta confirmado no NPAD.'
fi

# Utilitários de diagnóstico solicitados no prompt, se presentes no ambiente.
if command -v nvidia-smi >/dev/null; then
    nvidia-smi || printf '%s\n' 'GPU inacessível neste ambiente.'
else
    printf '%s\n' 'nvidia-smi indisponível neste ambiente.'
fi
if command -v nvcc >/dev/null; then
    nvcc --version
else
    printf '%s\n' 'nvcc indisponível neste ambiente. Consulte a lista de módulos.'
fi
