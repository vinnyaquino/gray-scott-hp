#!/usr/bin/env bash
# >>> PREENCHER APOS CONSULTAR O NPAD <<<
# Comando SOMENTE de consulta de particoes/nos/GPU. Nao ensinado nos PDFs.
CONSULTAR_FILAS=(PREENCHER)
COMPILADORES=(gcc nvc clang)

set -u
# Aula 22, p. 19: module spider. Nomes procurados nao garantem disponibilidade.
if type module >/dev/null 2>&1; then
    for nome in gcc nvhpc llvm cuda; do
        printf '\n--- module spider %s ---\n' "$nome"
        module spider "$nome" 2>&1 || true
    done
else
    printf 'Comando module indisponivel nesta sessao.\n'
fi

# Operacoes genericas de ambiente pedidas no prompt, fora dos PDFs.
printf '\nNo consultado (pode ser o login, nao o no do job):\n'
hostname
for compilador in "${COMPILADORES[@]}"; do
    if command -v "$compilador" >/dev/null 2>&1; then
        printf '\n--- %s ---\n' "$compilador"
        "$compilador" --version 2>&1 || true
    fi
done
if command -v nvidia-smi >/dev/null 2>&1; then
    printf '\n--- nvidia-smi: diagnostico solicitado no prompt ---\n'
    nvidia-smi || true
else
    printf '\nnvidia-smi indisponivel aqui; isso nao descreve todos os nos do NPAD.\n'
fi
if [[ ${CONSULTAR_FILAS[*]} == *PREENCHER* ]]; then
    printf '\nConsulta de filas/nos pendente: preencha CONSULTAR_FILAS.\n'
else
    "${CONSULTAR_FILAS[@]}"
fi
