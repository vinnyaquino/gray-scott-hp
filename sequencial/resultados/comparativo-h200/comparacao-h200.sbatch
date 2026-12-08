#!/bin/bash
#SBATCH --job-name=gs-compara-h200
#SBATCH --partition=gpu-4-h200
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --gres=gpu:1
#SBATCH --mem=4G
#SBATCH --time=00:05:00
#SBATCH --output=comparacao-%j.out
#SBATCH --error=comparacao-%j.err

set -euo pipefail
cd "$SLURM_SUBMIT_DIR"
out="comparacao-$SLURM_JOB_ID"
mkdir "$out"
export OMP_TARGET_OFFLOAD=MANDATORY OMP_NUM_THREADS=1
export GS_NO="$(hostname)"
export GS_GPU="$(nvidia-smi --query-gpu=name --format=csv,noheader | sort -u)"
printf 'Job %s em %s. GPU visível ao processo: %s\n' "$SLURM_JOB_ID" "$GS_NO" "${CUDA_VISIBLE_DEVICES:?}"
date -Is
nvidia-smi --query-gpu=index,name,uuid --format=csv
sha256sum gray_scott_cuda.cu gray_scott_vinicius.c comparacao-h200.sbatch

module load compilers/nvidia/cuda/12.6
nvcc --version
nvcc -O2 -arch=sm_90 gray_scott_cuda.cu -o "$out/gs_cuda"
module unload compilers/nvidia/cuda/12.6
module load compilers/nvidia/nvhpc/24.11
nvc -V
nvc -O3 -mp=gpu -gpu=cuda12.6,cc90 gray_scott_vinicius.c -lm -o "$out/gs_openmp"
module list

for n in 512 1024 2048; do
    for version in base otimizada; do
        for solver in cuda openmp; do
            stem="$out/${solver}-${n}-${version}"
            "$out/gs_$solver" "$version" "$n" 500 "$out/warmup.bin" > /dev/null
            for rep in 1 2 3 4 5; do
                "$out/gs_$solver" "$version" "$n" 500 "${stem}.bin" > "${stem}-${rep}.csv"
            done
        done
    done
done
rm "$out/warmup.bin"
date -Is
