#!/usr/bin/env bash
set -euo pipefail

# >>> PREENCHER APÓS CONSULTAR O NPAD <<<
PARTICAO="PREENCHER"
RECURSO_GPU=("PREENCHER") # Argumentos de sbatch para solicitar uma GPU, como itens Bash.
TEMPO_LIMITE="PREENCHER"
NOS=1
NOME_JOB="gray-scott-cuda"
LOG_SAIDA="%j.out"
LOG_ERRO="%j.err"
# Conjuntos definidos na ata, p. 1.
TAMANHOS=(512 1024 2048)
PASSOS=500
TAMANHO_FUMACA=32
PASSOS_FUMACA=3

modo=${1:-completo}
if [[ $modo != completo && $modo != fumaca ]]; then
    printf '%s\n' "Uso: $0 [completo|fumaca]" >&2
    exit 2
fi

# O script é submetido a partir da raiz e o Slurm mantém esse diretório no job.
if [[ ! -f cuda/gray_scott_cuda.cu ]]; then
    printf '%s\n' 'Execute o script a partir da raiz do projeto.' >&2
    exit 2
fi

if [[ -z ${SLURM_JOB_ID:-} ]]; then
    if [[ $PARTICAO == PREENCHER || ${RECURSO_GPU[0]} == PREENCHER || $TEMPO_LIMITE == PREENCHER ]]; then
        printf '%s\n' 'Preencha PARTICAO, RECURSO_GPU e TEMPO_LIMITE em scripts/02_rodar_job.sh.' >&2
        exit 2
    fi
    # PaScal Suite, pp. 10–11: sbatch, partição, nós, limite, logs e ID do job.
    # Opções passadas na chamada para permitir interpolar as variáveis do topo.
    exec sbatch --job-name="$NOME_JOB" --partition="$PARTICAO" --nodes="$NOS" \
        --time="$TEMPO_LIMITE" --output="$LOG_SAIDA" --error="$LOG_ERRO" \
        "${RECURSO_GPU[@]}" "$0" "$modo"
fi

source scripts/01_compilar.sh
carregar_ambiente_cuda
for executavel in bin/gray_scott_base bin/gray_scott_otimizada bin/ref_seq bin/compare_fields; do
    if [[ ! -x $executavel ]]; then
        printf 'Executável ausente: %s. Rode scripts/01_compilar.sh.\n' "$executavel" >&2
        exit 2
    fi
done

if [[ $modo == fumaca ]]; then
    TAMANHOS=("$TAMANHO_FUMACA")
    PASSOS=$PASSOS_FUMACA
fi
mkdir -p resultados
saida=$(mktemp -d "resultados/${modo}_${SLURM_JOB_ID}.XXXXXX")
printf 'Diretório de resultados: %s\n' "$saida"

for n in "${TAMANHOS[@]}"; do
    base="$saida/base_${n}_${PASSOS}"
    otimizada="$saida/otimizada_${n}_${PASSOS}"
    bin/gray_scott_base "$n" "$PASSOS" "$base.bin" > "$base.csv"
    bin/gray_scott_otimizada "$n" "$PASSOS" "$otimizada.bin" > "$otimizada.csv"
    bin/compare_fields "$n" "$base.bin" "$otimizada.bin" > "$saida/comparacao_${n}.csv"
    if [[ $modo == fumaca ]]; then
        ref="$saida/ref_seq_${n}_${PASSOS}.bin"
        bin/ref_seq "$n" "$PASSOS" "$ref"
        bin/compare_fields "$n" "$ref" "$base.bin" > "$saida/ref_vs_base.csv"
        bin/compare_fields "$n" "$ref" "$otimizada.bin" > "$saida/ref_vs_otimizada.csv"
    fi
done
