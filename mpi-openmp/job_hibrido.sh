#!/bin/bash
#SBATCH --job-name=gs_hibrido
#SBATCH --partition=amd-512
#SBATCH --nodes=1
#SBATCH --ntasks-per-node=128
#SBATCH --exclusive
#SBATCH --time=0-1:30
#SBATCH --output=slurm-%j.out

# Gray-Scott MPI + OpenMP em 1 nó amd-512 (128 núcleos, 8 nós NUMA)

cd "$SLURM_SUBMIT_DIR"

NUCLEOS=128
REPS=5
PASSOS=500

echo "Job $SLURM_JOB_ID em $(hostname) - $(date)"
lscpu | grep -E "Model name|Socket|Core\(s\) per|Thread\(s\) per|NUMA node\(s\)"
mpicc --version | head -1
mpirun --version | head -1

mpicc -O3 -ffp-contract=off -fopenmp gray_scott_hibrido.c -o gray_scott_hibrido || exit 1

# Cada processo fica com NUCLEOS/P núcleos vizinhos e espalha as threads por eles.
export OMP_PLACES=cores
export OMP_PROC_BIND=spread
MCA="--mca btl ^openib"

if mpirun $MCA -np 2 --map-by slot:PE=2 --bind-to core true > /dev/null 2>&1; then
    VINCULO=1
    echo "Afinidade: --map-by slot:PE=N --bind-to core"
else
    VINCULO=0
    echo "AVISO: mpirun nao aceitou --map-by slot:PE; rodando sem vinculo (--bind-to none)"
fi

# roda P T args...
roda() {
    local P=$1 T=$2
    shift 2
    local opcoes="--bind-to none"
    if [ $VINCULO = 1 ]; then
        opcoes="--map-by slot:PE=$((NUCLEOS / P)) --bind-to core"
    fi
    OMP_NUM_THREADS=$T mpirun $MCA -np $P $opcoes \
        -x OMP_NUM_THREADS -x OMP_PLACES -x OMP_PROC_BIND \
        ./gray_scott_hibrido "$@"
}

# grava ARQUIVO FAMILIA REP P T args...  (execução que falha não entra no CSV)
grava() {
    local arq=$1 fam=$2 rep=$3
    shift 3
    local linha
    linha=$(roda "$@")
    if [ -n "$linha" ]; then
        echo "$fam,$rep,$linha" >> "$arq"
    else
        echo "FALHOU: $fam rep=$rep P=$1 T=$2"
    fi
}

echo "== Bindings (8 x 16)"
if [ $VINCULO = 1 ]; then
    OMP_NUM_THREADS=16 mpirun $MCA -np 8 --map-by slot:PE=16 --bind-to core --report-bindings true 2>&1
fi

# Toda combinação P x T tem que dar o mesmo resultado que 1 x 1.
echo "== Validacao"
roda 1 1 257 250 200 0 valida_ref.bin > /dev/null
for cfg in "2 1" "3 4" "4 2" "5 5" "7 3" "8 16" "16 8" "128 1"; do
    for modo in 0 1; do
        set -- $cfg
        roda $1 $2 257 250 200 $modo valida_teste.bin > /dev/null
        if cmp -s valida_ref.bin valida_teste.bin; then r="OK"; else r="DIFERENTE"; fi
        echo "P=$1 T=$2 modo=$modo: $r"
    done
done
rm -f valida_teste.bin

# Campos finais para comparar com as outras versões.
roda 4 4 32 32 3 0 campo_32_3.bin
for n in 512 1024 2048; do
    roda 8 16 $n $n $PASSOS 0 campo_${n}_${PASSOS}.bin
done

# Escalabilidade forte: mesma grade, mais núcleos.
CAB="familia,rep,modo,nx,ny,passos,procs,threads,t_total,t_comp_max,t_comp_min,t_comm_max,t_comm_med,soma_u,soma_v"
echo "$CAB" > resultados_forte.csv

MPI_PURO="1 1,2 1,4 1,8 1,16 1,32 1,64 1,128 1"
OMP_PURO="1 1,1 2,1 4,1 8,1 16,1 32,1 64,1 128"
HIBRIDO="1 1,1 2,1 4,1 8,1 16,2 16,4 16,8 16"
COMBO128="1 128,2 64,4 32,8 16,16 8,32 4,64 2,128 1"

# mede FAMILIA REP MODO N "LISTA"
mede() {
    local fam=$1 rep=$2 modo=$3 n=$4 lista=$5
    IFS=',' read -ra cfgs <<< "$lista"
    for cfg in "${cfgs[@]}"; do
        set -- $cfg
        grava resultados_forte.csv $fam $rep $1 $2 $n $n $PASSOS $modo
    done
}

echo "== Escalabilidade forte"
for rep in $(seq 1 $REPS); do
    for n in 512 1024 2048; do
        mede mpi             $rep 0 $n "$MPI_PURO"
        mede openmp          $rep 0 $n "$OMP_PURO"
        mede hibrido         $rep 0 $n "$HIBRIDO"
        mede combo128        $rep 0 $n "$COMBO128"
        mede combo128_sobrep $rep 1 $n "$COMBO128"
    done
    echo "repeticao $rep pronta - $(date +%T)"
done

# Escalabilidade fraca: cada núcleo fica sempre com 2048 x 256 células.
echo "$CAB" > resultados_fraca.csv
echo "== Escalabilidade fraca"
for rep in $(seq 1 $REPS); do
    for fam in mpi openmp hibrido; do
        case $fam in
            mpi)     lista="$MPI_PURO" ;;
            openmp)  lista="$OMP_PURO" ;;
            hibrido) lista="$HIBRIDO" ;;
        esac
        IFS=',' read -ra cfgs <<< "$lista"
        for cfg in "${cfgs[@]}"; do
            set -- $cfg
            grava resultados_fraca.csv $fam $rep $1 $2 2048 $((256 * $1 * $2)) $PASSOS 0
        done
    done
    echo "repeticao $rep pronta - $(date +%T)"
done

echo "== Fim - $(date)"
echo "Linhas em resultados_forte.csv: $(($(wc -l < resultados_forte.csv) - 1))"
echo "Linhas em resultados_fraca.csv: $(($(wc -l < resultados_fraca.csv) - 1))"
