#!/usr/bin/env bash
# >>> PREENCHER APOS CONSULTAR O NPAD <<<
# Os PDFs nao ensinam o gerenciador nem sua sintaxe; sem #SBATCH inventado.
SUBMETER=(PREENCHER)
OPCOES_FILA_GPU=(PREENCHER) # Incluir particao, uma GPU, tempo e logs conforme NPAD.
EXECUTAR=(PREENCHER)       # Launcher confirmado; array vazio se execucao direta for permitida.
GPU_NOME="nao_informado"  # Nome confirmado NO NO ALOCADO; nao deduzir de flags.
TEAMS="${GS_TEAMS:-128}"
THREADS="${GS_THREADS:-128}"
TOLERANCIA="${GS_TOLERANCIA:-0.00001}" # Provisoria; A CONFIRMAR COM O GRUPO.

set -euo pipefail
# O agendador pode copiar este script para um spool; receber a raiz por argumento.
raiz="${3:-}"
if [[ -z $raiz ]]; then
    raiz=$(cd "$(dirname "$0")/.." && pwd)
fi
cd "$raiz"
acao="${1:-}"
modo="${2:-fumaca}"
if [[ $modo != fumaca && $modo != completo ]]; then
    printf 'Modo deve ser fumaca ou completo.\n' >&2
    exit 2
fi
if [[ $acao == submeter ]]; then
    if [[ ${SUBMETER[*]} == *PREENCHER* || ${OPCOES_FILA_GPU[*]} == *PREENCHER* ]]; then
        printf 'Submissao pendente: configure SUBMETER e OPCOES_FILA_GPU com o NPAD.\n' >&2
        exit 2
    fi
    "${SUBMETER[@]}" "${OPCOES_FILA_GPU[@]}" "$PWD/scripts_omp_gpu/02_rodar_job.sh" executar "$modo" "$PWD"
    exit
fi
if [[ $acao != executar ]]; then
    printf 'Uso: bash %s submeter|executar fumaca|completo\n' "$0" >&2
    exit 2
fi
if [[ ${EXECUTAR[*]} == *PREENCHER* ]]; then
    printf 'Configure EXECUTAR; use executar somente numa alocacao GPU autorizada.\n' >&2
    exit 2
fi
source scripts_omp_gpu/01_compilar.sh
carregar_compilador
for programa in gray_scott_omp_gpu ref_seq compare_fields; do
    [[ -x bin/$programa ]] || { printf 'Compile bin/%s antes.\n' "$programa" >&2; exit 2; }
done
mkdir -p resultados_omp_gpu
destino=$(mktemp -d "resultados_omp_gpu/${modo}_XXXXXX")
printf 'Resultados: %s\n' "$destino"
exec > >(tee "$destino/job.log") 2>&1
export GS_GPU="$GPU_NOME"
export GS_NO
GS_NO=$(hostname) # Metadado generico Linux, fora das aulas.
printf 'no=%s gpu=%s teams=%s threads=%s tolerancia=%s\n' \
    "$GS_NO" "$GS_GPU" "$TEAMS" "$THREADS" "$TOLERANCIA"
if [[ $modo == fumaca ]]; then
    tamanhos=(32)
    passos_lista=(1 2 3) # Paridade do swap e comparacao numerica.
else
    tamanhos=(512 1024 2048)
    passos_lista=(500)   # Ata, p. 1.
fi
for n in "${tamanhos[@]}"; do
    for passos in "${passos_lista[@]}"; do
        prefixo="$destino/N${n}_p${passos}"
        bin/ref_seq "$n" "$passos" "${prefixo}_ref.bin"
        for versao in base otimizada; do
            "${EXECUTAR[@]}" bin/gray_scott_omp_gpu "$versao" "$n" "$passos" \
                "${prefixo}_${versao}.bin" "$TEAMS" "$THREADS" > "${prefixo}_${versao}.csv"
            bin/compare_fields "$n" "${prefixo}_ref.bin" "${prefixo}_${versao}.bin" \
                "$TOLERANCIA" > "${prefixo}_ref_vs_${versao}.csv"
        done
        bin/compare_fields "$n" "${prefixo}_base.bin" "${prefixo}_otimizada.bin" \
            "$TOLERANCIA" > "${prefixo}_base_vs_otimizada.csv"
        printf 'Validado: N=%s passos=%s\n' "$n" "$passos"
    done
done
printf 'Concluido. Consulte os CSVs e job.log em %s\n' "$destino"
