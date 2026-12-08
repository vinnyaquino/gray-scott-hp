#!/bin/bash
#SBATCH --job-name=gs_hib_2nos
#SBATCH --partition=amd-512
#SBATCH --nodes=2
#SBATCH --ntasks-per-node=128
#SBATCH --exclusive
#SBATCH --time=0-1:00
#SBATCH --output=slurm-%j.out

# Gray-Scott MPI + OpenMP em 2 nós amd-512 (256 núcleos): parte dos halos passa pela rede.
# Os arquivos têm nomes próprios para este job poder rodar junto com o job_hibrido.sh.

cd "$SLURM_SUBMIT_DIR"

REPS=5
PASSOS=500

echo "Job $SLURM_JOB_ID em $SLURM_JOB_NODELIST - $(date)"
mpirun --version | head -1
mpicc -O3 -ffp-contract=off -fopenmp gray_scott_hibrido.c -o gs_hibrido_2nos || exit 1

export OMP_PLACES=cores
export OMP_PROC_BIND=spread
MCA="--mca btl ^openib"

# roda NUCLEOS P T args...
#   128: tudo no primeiro nó, cada processo com 128/P núcleos
#   256: metade dos processos em cada nó, cada um com 256/P núcleos
roda() {
    local nucleos=$1 P=$2 T=$3
    shift 3
    local mapa="slot:PE=$((128 / P))"
    if [ $nucleos = 256 ]; then
        mapa="ppr:$((P / 2)):node:PE=$((256 / P))"
    fi
    OMP_NUM_THREADS=$T mpirun $MCA -np $P --map-by $mapa --bind-to core \
        -x OMP_NUM_THREADS -x OMP_PLACES -x OMP_PROC_BIND \
        ./gs_hibrido_2nos "$@"
}

# grava ARQUIVO FAMILIA REP NUCLEOS P T args...  (execução que falha não entra no CSV)
grava() {
    local arq=$1 fam=$2 rep=$3
    shift 3
    local linha
    linha=$(roda "$@")
    if [ -n "$linha" ]; then
        echo "$fam,$rep,$linha" >> "$arq"
    else
        echo "FALHOU: $fam rep=$rep nucleos=$1 P=$2 T=$3"
    fi
}

echo "== Bindings (16 x 16 nos 2 nos)"
OMP_NUM_THREADS=16 mpirun $MCA -np 16 --map-by ppr:8:node:PE=16 --bind-to core --report-bindings hostname 2>&1

# Com processos nos dois nós, o resultado tem que ser igual ao de 1 x 1.
roda 128 1 1 257 300 200 0 valida2_ref.bin > /dev/null
for cfg in "2 128" "16 16" "256 1"; do
    for modo in 0 1; do
        set -- $cfg
        rm -f valida2_teste.bin
        roda 256 $1 $2 257 300 200 $modo valida2_teste.bin > /dev/null
        if cmp -s valida2_ref.bin valida2_teste.bin; then r="OK"; else r="DIFERENTE"; fi
        echo "2 nos P=$1 T=$2 modo=$modo: $r"
    done
done
rm -f valida2_teste.bin

# Mesmas grades com 128 núcleos (1 nó) e com 256 (2 nós).
CAB="familia,rep,modo,nx,ny,passos,procs,threads,t_total,t_comp_max,t_comp_min,t_comm_max,t_comm_med,soma_u,soma_v"
echo "$CAB" > resultados_2nos.csv

COMBO128="1 128,2 64,4 32,8 16,16 8,32 4,64 2,128 1"
COMBO256="2 128,4 64,8 32,16 16,32 8,64 4,128 2,256 1"

echo "== Escalabilidade forte (1 no x 2 nos)"
for rep in $(seq 1 $REPS); do
    for n in 2048 4096; do
        for modo in 0 1; do
            for par in "128:1no:$COMBO128" "256:2nos:$COMBO256"; do
                nucleos=${par%%:*}
                resto=${par#*:}
                fam=${resto%%:*}
                lista=${resto#*:}
                [ $modo = 1 ] && fam="${fam}_sobrep"
                IFS=',' read -ra cfgs <<< "$lista"
                for cfg in "${cfgs[@]}"; do
                    set -- $cfg
                    grava resultados_2nos.csv $fam $rep $nucleos $1 $2 $n $n $PASSOS $modo
                done
            done
        done
    done
    echo "repeticao $rep pronta - $(date +%T)"
done

# Escalabilidade fraca com 256 núcleos.
echo "$CAB" > resultados_fraca_2nos.csv
echo "== Escalabilidade fraca com 256 nucleos"
for rep in $(seq 1 $REPS); do
    grava resultados_fraca_2nos.csv mpi $rep 256 256 1 2048 $((256 * 256)) $PASSOS 0
    grava resultados_fraca_2nos.csv hibrido $rep 256 16 16 2048 $((256 * 256)) $PASSOS 0
done

echo "== Fim - $(date)"
echo "Linhas em resultados_2nos.csv: $(($(wc -l < resultados_2nos.csv) - 1)) (esperado 320)"
echo "Linhas em resultados_fraca_2nos.csv: $(($(wc -l < resultados_fraca_2nos.csv) - 1)) (esperado 10)"
