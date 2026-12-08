# Versão MPI + OpenMP (CPU)

**Responsável:** Juan Pablo Hortêncio Ferreira.

Implementação híbrida do modelo Gray-Scott em C, distribuindo a grade entre processos MPI e paralelizando as atualizações locais com threads OpenMP.

## Escopo

- Dividir a grade em faixas entre os processos MPI.
- Trocar as linhas de fronteira (halos) de U e V a cada iteração.
- Atualizar as regiões locais com OpenMP e matrizes auxiliares, preservando a consistência entre passos.
- Avaliar diferentes quantidades de processos e threads, comunicação e balanceamento de carga.
- Validar os campos finais de U e V contra a versão sequencial.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `gray_scott_comum.h` | Parâmetros, condição inicial e a conta de cada célula |
| `gray_scott_hibrido.c` | Versão MPI + OpenMP |
| `job_hibrido.sh` | Job de 1 nó: validação, escalabilidade forte e fraca |
| `job_hibrido_2nos.sh` | Job de 2 nós: custo da comunicação pela rede |
| `grafico.py` | Gera os gráficos e o `tabelas.md` a partir dos CSVs |
| `resultados_*.csv`, `fig_*.png`, `tabelas.md` | Medições feitas no NPAD e o que foi gerado delas |

## Implementação

- **Faixas de linhas:** cada processo fica com um bloco de linhas, mais uma linha de halo em cima e outra embaixo. Os processos formam um anel, e o último é vizinho do primeiro.
- **Troca de halos:** a cada passo, cada processo manda a primeira e a última linha de U e de V para os vizinhos.
  - Modo 0: `MPI_Sendrecv`, e depois o cálculo.
  - Modo 1: `MPI_Isend`/`MPI_Irecv`. O interior da faixa é calculado enquanto os halos chegam.
- **OpenMP:** uma única região paralela envolve todos os passos, e `omp for` divide as linhas da faixa. Só a thread principal chama o MPI (`MPI_THREAD_FUNNELED`).
- **First touch:** cada thread inicializa as linhas que vai calcular, para os dados ficarem no nó NUMA dela.
- **Mesmo resultado para qualquer divisão:** cada processo gera o quadrado central inteiro e guarda só as suas linhas.

## Compilação e execução

Precisa de um compilador C com OpenMP e de MPI. No NPAD foram usados GCC 8.5 e Open MPI 4.1.6.

```
mpicc -O3 -ffp-contract=off -fopenmp gray_scott_hibrido.c -o gray_scott_hibrido
OMP_NUM_THREADS=T mpirun -np P ./gray_scott_hibrido nx ny passos [modo] [saida.bin]
```

- `-ffp-contract=off` desliga o FMA, para o resultado bater bit a bit com a versão sequencial.
- `saida.bin` recebe U e depois V, em float32.
- Cada execução imprime uma linha CSV: `modo,nx,ny,passos,procs,threads,t_total,t_comp_max,t_comp_min,t_comm_max,t_comm_med,soma_u,soma_v`.
  - `t_comm` é o tempo dentro do MPI, e `t_comp` é o restante.
  - A razão `t_comp_max/t_comp_min` mostra o desequilíbrio de carga.

## Validação

- **Contra a referência sequencial sem FMA** (`gcc -ffp-contract=off`): idêntico bit a bit em 32², 257², 512² e 2048², nos dois modos.
- **Contra `N*_p500_ref.bin` de [`openmp-gpu/resultados`](../openmp-gpu/resultados):** erro máximo de 1,8×10⁻⁶ em 512², 1024² e 2048², dentro da tolerância de 10⁻⁵. Essa referência foi compilada com `nvc`, que usa FMA, como o CUDA. A diferença vem só dos últimos bits de cada conta.
- **Entre divisões:** os jobs comparam combinações P x T com 1 x 1 antes de medir, inclusive com processos nos dois nós.

## Jobs no NPAD

Os dois jobs usam a partição `amd-512` (128 núcleos por nó, 8 nós NUMA) com `--exclusive`, repetem cada medida 5 vezes e usam 500 passos.

- **`job_hibrido.sh` (1 nó, ~11 min):**
  - Escalabilidade forte em 512², 1024² e 2048², com MPI puro, OpenMP puro, híbrido e todas as divisões dos 128 núcleos.
  - Escalabilidade fraca com 2048 x 256 células por núcleo.
  - Afinidade: `--map-by slot:PE=128/P --bind-to core` dá a cada processo um bloco de núcleos vizinhos.
- **`job_hibrido_2nos.sh` (2 nós, ~8 min):**
  - Compara as grades 2048² e 4096² com 128 e com 256 núcleos.
  - Estende a escalabilidade fraca até 256 núcleos.
  - Afinidade: `--map-by ppr:P/2:node:PE=256/P` põe metade dos processos em cada nó.

```
scp -r -P 4422 mpi-openmp USUARIO@sc2.npad.ufrn.br:~/
cd ~/mpi-openmp && sbatch job_hibrido.sh && sbatch job_hibrido_2nos.sh
python grafico.py > tabelas.md
```

O primeiro comando roda no PC e o segundo no NPAD. Depois de trazer os CSVs de volta, o terceiro, no PC, gera os gráficos.

## Resultados

Os CSVs vêm dos jobs 2317016 (1 nó) e 2317037 (2 nós). Eles foram medidos antes de o ruído inicial passar a ser calculado em float, como nas outras versões. Os tempos não mudam, mas `soma_u` e `soma_v` de uma execução nova podem diferir a partir da 10ª casa.
