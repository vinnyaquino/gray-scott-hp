# Gray–Scott: resultados e validação

As versões paralelas usadas nesta análise estão no commit `2dda15e36cc7949cb80327747124178fe8715c83`. A referência é a versão sequencial de Matheus no NPAD (job [2317334](sacct-seq-2317334.txt)). Cada comparação usa os campos U e V em float32 após 500 passos e tolerância absoluta de 1e-5 por campo.

## Correção das saídas

| Grade | MPI+OpenMP: maior erro U ou V | OpenMP GPU: maior erro U ou V | CUDA H200: maior erro U ou V |
|---|---:|---:|---:|
| 512² | 1,193e-6 | 1,371e-6 | 1,252e-6 |
| 1024² | 2,087e-6 | 1,908e-6 | 2,146e-6 |
| 2048² | 1,610e-6 | 1,848e-6 | 1,729e-6 |

Os valores da tabela foram arredondados para cima. Os [JSONs de validação](validacao/) registram os erros por campo nas 18 comparações. O [gráfico](validacao-campos.png) mostra o erro máximo em relação à tolerância.

- **MPI+OpenMP, job 2322494.** Modos bloqueante e sobreposto, com quatro processos e duas threads por processo. [Implementação MPI+OpenMP](../../mpi-openmp/README.md)
- **OpenMP GPU, job 2320412.** Versões base e otimizada. [Campos finais publicados pelo grupo](../../openmp-gpu/resultados/resultados_2320412/)
- **CUDA, job 2322505.** Versões base e otimizada em uma NVIDIA H200. [Código CUDA usado na campanha](https://github.com/vinnyaquino/gray-scott-hp/blob/2dda15e36cc7949cb80327747124178fe8715c83/cuda/gray_scott_cuda.cu)

## Tempos das quatro versões

Em um núcleo Intel Xeon E5-2698 v3, as medianas de cinco execuções foram 2,202556 s (512²), 8,800823 s (1024²) e 34,675531 s (2048²). A coluna `seconds` das [amostras sequenciais](amostras.csv) mede a evolução dos campos.

![Tempo observado nas quatro versões](graficos/tempos-quatro-versoes.png)

O gráfico mostra a mediana de cinco amostras por série. O MPI+OpenMP usa oito processos e 16 threads por processo em CPU AMD. Essa série inclui as trocas de halos. As duas séries GPU usam as versões otimizadas do job 2322660 na mesma H200 e incluem as transferências. A comparação entre CPU e GPU descreve os tempos das configurações medidas, com recursos e intervalos de medição distintos.

## Speedup, eficiência e escalabilidade em CPU

![Escalabilidade forte e fraca com MPI+OpenMP](graficos/escalabilidade-mpi-openmp.png)

As curvas usam a família `hibrido` com comunicação bloqueante e a mediana de cinco amostras. A referência `T₁` é a execução do próprio híbrido com um processo e uma thread dentro de cada campanha. Assim o speedup mede a variação dos recursos no mesmo ambiente AMD. Nas tabelas do Juan, a referência agrega as famílias com `1 × 1`, o que explica pequenas diferenças numéricas.

Na **escalabilidade forte**, a grade fica fixa. O speedup é `T₁/Tₚ`, e a eficiência é `T₁/(p × Tₚ)`, com `p` igual ao total de núcleos. Com 128 núcleos (8 × 16) e grade 2048², o speedup foi **42,14×** e a eficiência, **32,9%**. Para 512², foram **12,46×** e **9,7%**. Nas mesmas configurações, a razão entre os tempos medianos de comunicação máxima e tempo total foi **70,8%** na grade menor e **49,2%** na maior. A razão entre os tempos medianos de cálculo máximo e mínimo entre processos ficou entre **1,21 e 1,27** nas três grades. Comunicação e desequilíbrio variam com a divisão de processos e threads.

Na **escalabilidade fraca**, a carga cresce em `2048 × 256` células por núcleo. A eficiência `T₁/Tₚ` foi **99,1%** com 8 núcleos, **68,0%** com 64 e cerca de **20,3%** com 128 e 256 núcleos. Apenas o ponto de 256 núcleos da curva está em dois nós. [Escala forte](../../mpi-openmp/resultados_forte.csv) · [Escala fraca em um nó](../../mpi-openmp/resultados_fraca.csv) · [Escala fraca em dois nós](../../mpi-openmp/resultados_fraca_2nos.csv) · [Experimentos de comunicação e balanceamento do Juan](../../mpi-openmp/tabelas.md)

## Comparação entre CUDA e OpenMP GPU na H200

O job [2322660](comparativo-h200/sacct-2322660.txt) executou as duas implementações na mesma NVIDIA H200. Foram 500 passos, um aquecimento e cinco medições por configuração. Todas as 12 saídas finais passaram na comparação com o sequencial. O maior erro absoluto foi 2,14577 × 10⁻⁶, abaixo da tolerância de 10⁻⁵.

| Grade | CUDA otimizada (ms) | OpenMP GPU otimizada (ms) | Razão OpenMP / CUDA |
|---|---:|---:|---:|
| 512² | 4,426 | 9,320 | 2,11× |
| 1024² | 6,179 | 25,029 | 4,05× |
| 2048² | 16,444 | 122,284 | 7,44× |

A tabela usa a mediana do tempo total. As duas implementações medem as transferências e os 500 passos, com a inicialização dos campos e a gravação de arquivos fora desse intervalo. O OpenMP inclui o custo do mapeamento e da liberação dos dados no tempo medido. O CUDA aloca os buffers antes de iniciar o cronômetro. A razão descreve o tempo total das implementações testadas nesse ambiente.

![Comparação das versões GPU na H200](graficos/cuda-openmp-h200.png)

Na grade 2048², a otimização OpenMP reduziu a soma das medianas das etapas de ida e volta de cerca de **2.442 ms** para **5,93 ms**, incluindo o mapeamento. A mediana do cálculo permaneceu próxima de **116 ms**. O ganho total observado nessa versão veio principalmente de manter os campos na GPU entre os passos.

[60 amostras](comparativo-h200/amostras.csv) · [Medianas e dispersão das versões base e otimizada](comparativo-h200/medianas.csv) · [Erros por campo](comparativo-h200/validacao.csv) · [Script usado no NPAD](comparativo-h200/comparacao-h200.sbatch)

Para repetir a campanha, prepare o diretório de execução a partir da raiz do repositório. Depois, transfira o diretório para o NPAD e execute `sbatch comparacao-h200.sbatch` dentro dele.

```sh
mkdir -p comparativo-h200
git show 2dda15e:cuda/gray_scott_cuda.cu > comparativo-h200/gray_scott_cuda.cu
git show 2dda15e:openmp-gpu/gray_scott_vinicius.c > comparativo-h200/gray_scott_vinicius.c
cp sequencial/resultados/comparativo-h200/comparacao-h200.sbatch comparativo-h200/
```

## Campanha inicial CUDA em H200

Mediana de cinco execuções após aquecimento, em segundos. [CSV com as medianas CUDA](medianas-cuda-h200.csv)

| Grade | Base total | Otimizada total | Otimizada cálculo | Otimizada H2D | Otimizada D2H |
|---|---:|---:|---:|---:|---:|
| 512² | 0,004803 | 0,004430 | 0,004301 | 0,000080 | 0,000049 |
| 1024² | 0,007271 | 0,006183 | 0,005824 | 0,000199 | 0,000162 |
| 2048² | 0,020462 | 0,016457 | 0,015110 | 0,000658 | 0,000687 |

Cada coluna é uma mediana independente. A soma das medianas por etapa pode diferir da mediana do total. O tempo total começa imediatamente antes da cópia para a GPU e termina após a cópia de volta, com a inicialização e a gravação de arquivos fora desse intervalo.

## Interpretação e limite

Os resultados de campanhas anteriores usaram OpenMP GPU em A100, MPI+OpenMP em CPU AMD e o sequencial em CPU Intel. As diferenças de hardware, repetições e intervalos medidos limitam a comparação direta entre essas campanhas. [Tempos OpenMP GPU em A100](../../openmp-gpu/resultados/tempos_omp_gpu.csv) · [Amostras MPI+OpenMP](../../mpi-openmp/resultados_forte.csv) · [Tabelas e gráficos MPI+OpenMP](../../mpi-openmp/README.md#resultados)

Em 08/12/2026, o job CUDA 2322495 aguardava uma A100 no NPAD. A campanha na H200 já fornece o comparativo na mesma GPU. A A100 fica como medição complementar.

Para regenerar os gráficos do relatório, instale o Matplotlib e execute `python3 sequencial/scripts/gera_graficos.py` na raiz do repositório.
