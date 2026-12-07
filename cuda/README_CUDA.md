# Gray-Scott em CUDA

Implementação da parte de Maria Cecília para IMD1116. O utilitário `tools/ref_seq.c` serve para teste local. O baseline oficial é de Matheus.

## Compilar e executar

No NPAD, preencha `MODULO_CUDA`, `ARCH_GPU` e, se necessário, `MODULO_COMPILADOR` no script de compilação. Preencha a partição, os argumentos para solicitar uma GPU e o limite de tempo no script do job. Siga o [roteiro de transferência e execução no NPAD](docs/COMANDOS_NPAD.md).

```bash
bash scripts/01_compilar.sh
bash scripts/02_rodar_job.sh fumaca
```

O job de fumaça usa uma GPU visível, uma grade de 32 × 32 e três passos. Ele executa a base, a otimizada e a referência, e compara os campos das duas variantes CUDA com a referência. O CSV deve identificar a GPU na coluna `gpu`. Os arquivos `ref_vs_base.csv` e `ref_vs_otimizada.csv` devem apresentar erros absolutos máximos de até `1e-5` em U e V. O job retorna erro se uma comparação falhar. Veja o diretório e os erros nos logs `ID.out` e `ID.err`.

Depois do teste curto, submeta os três tamanhos da ata com 500 passos e duas variantes por tamanho.

```bash
bash scripts/02_rodar_job.sh completo
```

Em um nó GPU já alocado, ambos os binários aceitam `N passos saida.bin [bloco_x bloco_y]`. Exemplo para testar a variante otimizada com o mesmo bloco da base e isolar a mudança no tipo de memória host.

```bash
bin/gray_scott_otimizada 512 500 otimizada_16x16.bin 16 16
```

## Arquivos de saída e validação

Cada job grava seus arquivos num diretório próprio em `resultados/`. Um binário contém primeiro os `N*N` valores de U e depois os `N*N` de V, em `float` nativo de 32 bits, na ordem das linhas, sem cabeçalho. O tamanho esperado é `8*N*N` bytes. Para comparar em máquinas diferentes, use a mesma representação e ordem de bytes. Este formato precisa ser adotado pelas outras versões do grupo.

```text
versao,N,passos,bloco,t_kernel,t_h2d,t_d2h,t_total,gpu
```

Os tempos estão em segundos. O intervalo total começa antes da primeira cópia H2D e termina após a cópia D2H. Exclui inicialização, alocação e escrita em disco. A fase de kernels inclui lançamentos, sincronizações e troca de ponteiros. As fases H2D e D2H abrangem um par de campos por transferência de memória. As medições começam no primeiro passo de cada processo, sem aquecimento separado. Para comparar desempenho, use as duas linhas do mesmo tamanho, número de passos e GPU. Divida o tempo da base pelo da otimizada para obter o ganho em cada fase.

```bash
make tools
bin/ref_seq 32 3 ref.bin
bash scripts/03_comparar.sh 32 ref.bin cuda.bin 1e-5
```

Substitua `cuda.bin` pelo binário que deseja validar, inclusive um campo final do OpenMP GPU no mesmo formato. Por campo, o comparador imprime `max(|candidato - referência|)` e esse valor dividido por `max(|referência|)`. Para uma referência toda zero, o relativo é zero se os campos são idênticos e infinito se diferem. O retorno é 0 dentro da tolerância absoluta, 1 acima e 2 para entrada inválida.

## Modelo e decisões

- **A confirmar com o grupo.** `common/params.h` concentra Du = 0,16, Dv = 0,08, F = 0,035, k = 0,060 e dt = 1. O modelo usa Euler explícito, laplaciano de cinco pontos e contorno periódico. A macro `GS_PERIODIC=0` no cabeçalho troca a política por replicação do ponto de borda. As concentrações começam em U = 1 e V = 0, com uma região central de lado igual a 10% da dimensão (mínimo um ponto) em U = 0,50 e V = 0,25, mais ruído uniforme de amplitude 0,01. A ata fixa a semente 42. Para a validação oficial, as versões devem usar a mesma inicialização, incluindo a implementação de `rand()`, a precisão e a estratégia de contorno. Ata, pp. 1–2
- **Atualização.** Uma thread calcula reação e difusão para uma célula, lendo U e V da geração atual e escrevendo as duas concentrações na geração seguinte. As duas gerações ocupam buffers distintos, trocados após a sincronização de cada lançamento. Ata, p. 1 · Aula 14, pp. 17–30 · Aula 15, pp. 3–14
- **Comparação base e otimizada.** A base usa bloco 16 × 16 e memória host comum. A otimizada usa bloco 32 × 8, com mais threads consecutivas no eixo de dados contíguos, e memória host fixada para as cópias. Ambas executam o mesmo kernel e permitem controlar as dimensões do bloco. O efeito depende do dispositivo e deve ser confirmado pelas medições no NPAD. Aula 14, p. 34 · Aula 15, pp. 3–14 · Aula 16, pp. 17–19 e 32–40
- **Tempos e diagnóstico.** Medição com `omp_get_wtime` no host, sincronização com `cudaDeviceSynchronize` e impressão de erros conforme o status retornado. Os limites do grid/bloco e o nome da GPU padrão vêm de `cudaGetDeviceProperties`. Aula 05, p. 39 · Aula 14, p. 34 · Aula 16, pp. 37–39
