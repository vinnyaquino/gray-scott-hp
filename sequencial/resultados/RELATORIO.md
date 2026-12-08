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

## Tempos sequenciais

Em um núcleo Intel Xeon E5-2698 v3, as medianas de cinco execuções foram 2,202556 s (512²), 8,800823 s (1024²) e 34,675531 s (2048²). A coluna `seconds` das [amostras sequenciais](amostras.csv) mede a evolução dos campos.

## Tempos CUDA em H200

Mediana de cinco execuções após aquecimento, em segundos. [CSV com as medianas CUDA](medianas-cuda-h200.csv)

| Grade | Base total | Otimizada total | Otimizada cálculo | Otimizada H2D | Otimizada D2H |
|---|---:|---:|---:|---:|---:|
| 512² | 0,004803 | 0,004430 | 0,004301 | 0,000080 | 0,000049 |
| 1024² | 0,007271 | 0,006183 | 0,005824 | 0,000199 | 0,000162 |
| 2048² | 0,020462 | 0,016457 | 0,015110 | 0,000658 | 0,000687 |

Cada coluna é uma mediana independente. A soma das medianas por etapa pode diferir da mediana do total. O tempo total começa imediatamente antes da cópia para a GPU e termina após a cópia de volta, com a inicialização e a gravação de arquivos fora desse intervalo.

## Interpretação e limite

As medições combinam OpenMP GPU em A100, CUDA em H200, MPI+OpenMP em CPU AMD e o sequencial em CPU Intel. As diferenças de hardware, repetições e intervalos medidos limitam a comparação direta de desempenho. [Tempos OpenMP GPU](../../openmp-gpu/resultados/tempos_omp_gpu.csv) · [Amostras MPI+OpenMP](../../mpi-openmp/resultados_forte.csv) · [Tabelas e gráficos MPI+OpenMP](../../mpi-openmp/README.md#resultados)

Em 08/12/2026, o job CUDA 2322495 aguardava uma A100 no NPAD. A comparação nessa GPU depende da conclusão do job e de medições com o mesmo intervalo e número de repetições nas duas versões.
