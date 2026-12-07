# Inventário das aulas para a versão OpenMP GPU

**Integrante:** Vinícius Aquino. **Data da análise:** 07/12/2026.

**Etapa concluída:** leitura e planejamento. A implementação depende da aprovação prevista em `documents/prompt.md`, seção **ORDEM DE TRABALHO**, item 1. Este documento não afirma que o código foi implementado ou que houve execução no NPAD.

## 1. Material analisado e método

Foram examinados os **22 PDFs de `documents/aulas/`, totalizando 694 páginas**, além das 7 páginas de `Projeto_Final.pptx.pdf` e das 2 páginas de `Ata_Reuniao_1_Gray_Scott.pdf`. Os dois arquivos da aula 19 são idênticos: mesmo SHA-256 `99fe6fefccce1160b01b48ed83765c90b153dcca79354ed30f6294e3f3781f3e`. Descontando essa duplicata, são 21 aulas distintas e 650 páginas de aulas.

A leitura combinou extração de texto de todas as páginas, renderização e OCR de todas as páginas das aulas e conferência visual dos exemplos decisivos. Isso foi necessário porque diversos códigos estão inseridos como imagens e não aparecem na extração textual. Por exemplo, `collapse(2)` está na imagem da aula 10, p. 20, e as funções de consulta de dispositivos estão nas imagens da aula 13, pp. 26–28.

Nenhum PDF ficou integralmente ilegível ou sem texto extraível. A página 46 da aula 18 não possui texto extraível; a renderização confirma que ela está vazia, salvo a identidade visual da instituição. O extrator emitiu avisos de formatação interna em alguns PDFs, mas concluiu a extração; as imagens foram complementadas por OCR. OCR pode distorcer pontuação de código, portanto os exemplos visuais críticos foram conferidos no slide, sem copiar automaticamente o texto reconhecido.

**Limites da leitura:** referências bibliográficas, URLs e capturas de sites dentro dos slides foram lidas como parte dos PDFs; os sites e livros citados não foram consultados. Não houve pesquisa na internet. A aula 14 não está entre os arquivos fornecidos. Também não há um manual operacional separado do NPAD/PaScal na pasta de aulas.

As referências abaixo usam a **posição da página no PDF, começando em 1**. Os códigos A01, A02 etc. identificam os nomes completos na tabela. As datas, versões e configurações mostradas nos slides são exemplos do material, não uma confirmação da configuração atual do cluster.

## 2. Inventário por PDF

| ID | PDF em `documents/aulas/` | Páginas | Tema, recursos e relação com esta parte |
| --- | --- | ---: | --- |
| A01 | `01_Introduo (2).pdf` | 18 | Introdução a HPC, aplicações e organização da disciplina (pp. 3–14). Exercício em C de matriz-vetor por linhas/colunas e medição de tempo (p. 16). Fundamenta localidade e comparação experimental; não ensina offloading ou API OpenMP. |
| A02 | `02_Conceitos_Basicos (2).pdf` | 19 | Arquitetura de Von Neumann, hierarquia de memória e localidade (pp. 3–7); pipeline e dependências (pp. 8–12); compilador, desenrolamento, software pipelining e vetorização (pp. 13–17). Comparação de níveis O0/O2/O3 (p. 18). Não apresenta diretivas de offloading. |
| A03 | `03_ProcessosThreads (2).pdf` | 17 | Processos, threads, memória compartilhada e condições de corrida (pp. 4–13). Exemplos C com `fork`, `wait`, pthreads, `stdio.h` e `stdlib.h` (pp. 15–16). Serve de base para evitar escritas concorrentes; essas APIs de processos/threads não são necessárias na versão GPU. |
| A04 | `04_ProgramaoParalela (2).pdf` | 40 | Concorrência, paralelismo e modelos de memória (pp. 4–9); comunicação, granularidade, speedup, eficiência, Amdahl, Gustafson e escalabilidade forte/fraca (pp. 10–29); sincronização, comunicação, carga, ociosidade e latência (pp. 30–37); trapézio (pp. 38–39). Não introduz sintaxe de offloading. |
| A05 | `05_OpenMP (2).pdf` | 39 | OpenMP, fork/join, `omp.h`, `parallel`, `for`, `parallel for`, `num_threads`, `OMP_NUM_THREADS`, `omp_get_thread_num`, `omp_get_num_threads`, `omp_set_num_threads` (pp. 8–25, 33–38). Compilação C com `gcc -fopenmp` (pp. 26–28). `omp_get_wtime()` (p. 39). |
| A06 | `06_OpenMP.pptx (2).pdf` | 20 | Exclusão mútua e corridas (pp. 2–7); `critical` e nomes de regiões críticas (pp. 11–14); `atomic`, inclusive quadro com `update`, `read`, `write`, `capture` (pp. 15–16); redução e `reduction` (pp. 17–19); validação e tempos médios (p. 20). Não é necessário serializar as atualizações independentes de células com essas diretivas. |
| A07 | `07_OpenMP_Clausulas_Comp_Escalonamento (2).pdf` | 22 | `shared`, `default(shared/none)`, `private`, `firstprivate`, `lastprivate`, `reduction` (pp. 3–11). Cronometragem com `omp_get_wtime` (p. 12). `schedule(static/dynamic/guided/auto/runtime)`, chunks, `OMP_SCHEDULE`, `omp_set_schedule` (pp. 15–21). Comparação experimental (p. 22). |
| A08 | `08_OpenMP_Sections_Sincro.pptx (2).pdf` | 26 | `barrier`, `single`, `master`, barreiras implícitas e `nowait` (pp. 2–13); particionamento de dados/tarefas (pp. 14–17); `sections`, `section`, paralelismo aninhado e `omp_set_nested(1)` (pp. 18–24). Não confundir uma barreira de threads de CPU com sincronização global entre equipes na GPU. |
| A09 | `09_OpenMP_Paralelismo_Irregular.pptx (2).pdf` | 25 | Paralelismo trivial, regular e irregular (pp. 3–13). `task`, `single`, `taskwait`, `barrier` (pp. 14–18); `omp_lock_t`, `omp_init_lock`, `omp_set_lock`, `omp_unset_lock`, `omp_test_lock`, `omp_destroy_lock` (pp. 19–22). `taskloop`, `target` e `teams` são mencionados na classificação de tarefas (p. 14), sem substituir o tratamento específico das aulas 11/13. Gray-Scott tem trabalho regular por célula; tarefas e locks seriam complexidade desnecessária. |
| A10 | `10_Arquiteturas_Paralelas (2).pdf` | 53 | Níveis de paralelismo e arquiteturas, memória compartilhada/distribuída, SIMD/MIMD, UMA/NUMA (pp. 3–37); **exemplo visual de `parallel for collapse(2)` (p. 20)**. Aceleradores, memória separada e minimização de transferências (pp. 38–39); GPU, SMs e arquitetura (pp. 42–50). NPAD aparece como ambiente a analisar e em um diagrama de hardware (pp. 11–12, 51), sem roteiro de submissão. |
| A11 | `11_OpenMP_GPU.pptx (2).pdf` | 29 | Host/device e funcionamento do offloading (pp. 4–11); `target` (p. 12); `map(to/from/tofrom/alloc)`, seções de arrays e boas práticas (pp. 13–17); `target nowait` (p. 18); `teams`, `num_teams`, `thread_limit` (pp. 19–22); `distribute`, `parallel for` e combinação `target teams distribute parallel for` (pp. 23–25). Compiladores/flags GPU (p. 26). Experimento CPU/GPU e custo de transferência (p. 27). |
| A12 | `12_Avaliao_de_desempenho_e_escalabilidade.pptx (1).pdf` | 26 | Afinidade/NUMA e escalonamento de threads (pp. 3–9); `OMP_PROC_BIND` com `false`, `true`, `spread`, `close`, `master` (p. 10); speedup, eficiência, forte/fraca e gráficos (pp. 11–21); PaScal e tarefa no NPAD (pp. 22–24). Não apresenta comandos de fila, solicitação de GPU, SSH ou carregamento de compilador. |
| A13 | `13_OpenMP_GPU_Transferencia_Dados.pptx (2).pdf` | 34 | `map` e seções (pp. 3–8); `target data` e persistência (pp. 9–14); `target enter data`, `target update to/from`, `target exit data`, `map(delete:)`, `malloc/free` (pp. 15–21); `if`/`if(target:...)` (p. 22), `depend` (p. 23), `simd` (pp. 24–25). `omp_get_num_devices`, `omp_get_device_num`, `omp_get_default_device`, `omp_set_default_device`, `device` (pp. 26–30). Redução/atômicas na GPU (p. 31). Comparação base/otimizada e transferências (p. 32). Principal referência desta implementação. |
| A15 | `15_Cuda.pptx-1.pdf` | 21 | Dados e grids multidimensionais, blocos/threads, `dim3`, índices e matriz em vetor linear (pp. 3–14); NPP e filtro de imagem, incluindo exemplo de `nppiFilterBox_8u_C1R` (pp. 15–19). Aproveitar a organização por linhas e a ideia de correspondência entre índice e célula; não introduzir CUDA/NPP na versão OpenMP. |
| A16 | `16_Cuda_Warps.pptx.pdf` | 42 | Redução/CUB (pp. 1–3); SIMT, warps, divergência, ocultação de latência e ocupação (pp. 6–36); `cudaGetDeviceCount`, `cudaGetDeviceProperties`, `cudaGetErrorString` e propriedades de hardware (pp. 37–39); experimentação (p. 40). Fundamenta a discussão da GPU, mas não é necessário usar a biblioteca CUDA para implementar a parte de Vinícius. |
| A17 | `17-_Introduo_-_MPI.pptx.pdf` | 55 | Memória distribuída, SPMD, comunicadores, ranks, inicialização/finalização (pp. 4–32). `mpicc`/`mpirun` (p. 33); `MPI_Send/Recv`, `Isend/Irecv`, `Wait/Test`, modos síncrono, pronto e bufferizado (pp. 34–53); `MPI_Wtime` e latência/largura de banda (p. 54). Não implementaremos MPI nesta parte. |
| A18 | `18-_MPI_-_Comunicao_P2P_e_Dados_Derivados.pptx.pdf` | 59 | Comunicação não bloqueante e famílias `MPI_Wait*`/`MPI_Test*` (pp. 2–8); deadlocks e `MPI_Sendrecv` (pp. 9–22); agregação e tipos derivados, `MPI_Type_vector`, `MPI_Type_create_struct`, certificação/liberação dos tipos, alinhamento/padding e `MPI_Type_create_resized` (pp. 24–57); tarefa líder–trabalhador (p. 58). Página 46 vazia. Sem nova técnica OpenMP GPU. |
| A19a | `19-_MPI_-_Comunicao_Coletiva.pptx (1).pdf` | 44 | Coletivas `MPI_Barrier`, `Bcast`, `Scatter/Scatterv`, `Gather/Allgather`, `Reduce/Allreduce` (pp. 2–30); grupos/comunicadores, `MPI_Comm_group`, `MPI_Group_incl/excl`, `MPI_Comm_create/split` (pp. 31–42); experimento em pelo menos dois nós do NPAD (p. 43). Sem comandos de submissão. |
| A19b | `19-_MPI_-_Comunicao_Coletiva.pptx.pdf` | 44 | Cópia binariamente idêntica de A19a; mesmas páginas e recursos. Não constitui uma segunda fonte independente. |
| A20 | `20-_MPI_-_Programao_Hibrida.pptx.pdf` | 22 | Paralelismo entre/dentro de nós (pp. 3–8); níveis `MPI_THREAD_*`, `MPI_Init_thread` e sincronização OpenMP (pp. 9–19); comunicação MPI no host com computação OpenMP GPU (p. 20); exercício híbrido com seleção CPU/GPU (p. 21). Não requer ampliar a parte de Vinícius para MPI. |
| A21 | `21_-_Multiplas_GPUs.pptx.pdf` | 16 | Multi-GPU, `cudaMemcpyPeer`, seleção de dispositivo e peer access (pp. 3–5); CUDA-aware MPI, UVA, IPC, GPUDirect e consulta de suporte com `ompi_info`/`MPIX_Query_cuda_support` (pp. 6–12); NVSHMEM e NCCL (pp. 13–15). São conteúdos existentes, mas fora do escopo simples de uma GPU com OpenMP. |
| A22 | `22_-_Profiling_.pptx.pdf` | 23 | Gargalos e métricas (pp. 3–6); amostragem/instrumentação, exemplo `pascalops.h`, `pascal_start/stop` (pp. 7–9); Roofline, intensidade aritmética e limitações de computação/memória (pp. 10–18); PaScal, TAU, VTune, LIKWID (pp. 19–23). **Captura de `module spider tau` e `module -r spider '.*tau.*'` (p. 19)**. Não fornece um fluxo de carregamento do compilador ou submissão de jobs. |

### Documentos do projeto

| Documento | Páginas relevantes | Requisitos para Vinícius |
| --- | --- | --- |
| `documents/Projeto_Final.pptx.pdf` | 2–4 | Problema BSP; quatro versões; C/C++; análise de tempo, speedup, eficiência, forte/fraca, transferências e comparação OpenMP GPU/CUDA. |
| `documents/Projeto_Final.pptx.pdf` | 5–7 | Apresentação oral, demonstração de código, divisão de trabalho e cronograma. Favorece uma implementação que possa ser explicada passo a passo. |
| `documents/Ata_Reuniao_1_Gray_Scott.pdf` | 1–2 | Matrizes U/V, estados anteriores e auxiliares, semente 42, perturbação central, grades 512/1024/2048, inicialmente 500 passos, mesmos parâmetros, experimentos no NPAD e validação dos campos. Vinícius responde por `target`, `map`, `target data` e redução de transferências. |

## 3. PERMITIDO

Esta seção distingue recursos efetivamente mostrados nas aulas de escolhas específicas do problema autorizadas pelo prompt. **Um recurso estar coberto não obriga a usá-lo.** O conjunto proposto para o programa é pequeno.

### 3.1 Conjunto principal de OpenMP para o código

| Recurso | Referência exata | Uso proposto |
| --- | --- | --- |
| C, laços, vetores e `omp.h` | A05, pp. 16–27, 34–39; A13, pp. 19–21 | Um programa C legível, com inicialização, execução, medição e gravação bem separadas. |
| `malloc`, `free`, `sizeof`, vetores alocados dinamicamente | A13, pp. 19–21 | Alocar campos atuais e auxiliares. A indexação por linhas também aparece em A15, p. 13. |
| `target` | A11, pp. 9–12 | Enviar o cálculo da difusão e reação ao dispositivo. |
| `teams distribute parallel for` combinado com `target` | A11, pp. 19–25 | Distribuir células entre equipes e threads. |
| `collapse(2)` | **A10, p. 20, código em imagem** | Aplicar a dois laços aninhados sobre linhas/colunas. O exemplo do slide é em CPU; seu uso no laço de offloading combina esse recurso com a construção ensinada em A11, p. 25. Não atribuir ao slide um exemplo GPU que ele não mostra. |
| `num_teams`, `thread_limit` | A11, p. 21 | Parâmetros configuráveis. Registrar que são configurações solicitadas/limites, não contagens efetivamente medidas. |
| `map(to:)`, `map(from:)`, `map(tofrom:)`, `map(alloc:)` | A11, pp. 13–17; A13, pp. 3–7 | Transferir entradas/resultados e alocar auxiliares sem copiar conteúdo inútil. |
| Seções `vetor[0:N]` | A11, p. 16; A13, pp. 6, 15–21 | Mapear os elementos, não apenas o endereço de um ponteiro. |
| `target data` | A13, pp. 9–14 | Manter os quatro campos mapeados durante todas as iterações na variante otimizada. |
| `target update to/from` | A13, pp. 16–17, 19–21 | Alternativa para transferências explicitamente delimitadas; na variante otimizada, nenhuma atualização de campos dentro do laço temporal. |
| `target enter data`, `target exit data`, `map(delete:)` | A13, pp. 14–21 | Alternativa não estruturada coberta, caso deixe a medição mais clara. `delete` aparece no código das pp. 19 e 21. |
| Execução síncrona de `target`, sem `nowait` | A11, pp. 11, 18 | Terminar um passo antes de consumir seus resultados no próximo. As equipes não possuem uma barreira global entre si (A11, p. 20); cada passo será uma nova região `target`. |
| `omp_get_wtime()` | A05, p. 39; A07, p. 12 | Medir intervalos de tempo no host, em segundos. |
| `omp_get_num_devices()` | A13, p. 26 | Consultar a disponibilidade de dispositivos antes do experimento. |
| `omp_get_device_num()` | A13, p. 27 | Consultar o dispositivo dentro de `target` e imprimir diagnóstico. Como desenho proposto, comparar também com a consulta no host; não presumir que simplesmente existir um dispositivo prova que houve offloading. |
| `omp_get_default_device()`, `omp_set_default_device()`, `device(...)` | A13, pp. 28–30 | Selecionar/identificar o dispositivo se necessário; a versão simples pode usar o dispositivo padrão. |

### 3.2 Compilação e análise permitidas pelas aulas

**Cuidado de leitura:** o título de A13, p. 18, diz “exit update”, mas o código exibido e os exemplos das pp. 19–21 usam `target exit data`. A implementação deve seguir a diretiva do código, sem criar uma diretiva a partir desse título.

- **Compilação CPU para checagem, sem comprovar GPU:** `gcc -fopenmp ... -o ...` está em A05, pp. 26–28. O prompt autoriza no máximo checagens locais sem GPU; nenhum offloading será executado localmente.
- **Exemplos GCC GPU:** A11, p. 26, mostra `-fopenmp -foffload=nvptx-none -fno-stack-protector` e outro comando com `-foffload-options=-march=sm_80`. São alternativas de exemplo; a arquitetura `sm_80` não será assumida como a GPU do job.
- **Outros compiladores:** a tabela de A11, p. 26, mostra NVC/NVFortran (`-mp`, `-mp=gpu`, `-gpu=<cc>`) e Clang (`-fopenmp`, `-fopenmp-targets=<target>`, alvo NVIDIA `nvptx64-nvidia-cuda`, `-Xopenmp-target -march=<arch>`). A escolha depende do ambiente realmente disponível. Não combinar flags de famílias diferentes.
- **Otimização do compilador:** A02, p. 18, propõe comparar O0/O2/O3. Usar o mesmo nível na base e na otimizada, sem acrescentar flags de matemática agressiva não documentadas.
- **Consulta de módulos:** `module spider` aparece no exemplo de TAU em A22, p. 19. Adaptar o nome procurado para um compilador é uma aplicação dessa consulta, não uma afirmação de que o módulo existe.
- **Desempenho:** comparar tempos e transferências como em A11, p. 27, e A13, p. 32; explicar speedup/eficiência e forte/fraca com A04, pp. 10–29, e A12, pp. 11–23. Variar equipes em uma única GPU não equivale, por si só, a medir escalabilidade entre múltiplas GPUs/nós.
- **Interpretar, antes de otimizar mais:** localidade (A02, p. 7), dados residentes (A10, pp. 38–39; A13, pp. 9–14), limites de ocupação e divergência (A16, pp. 17–36) e gargalos de memória/computação (A22, pp. 5–18).

### 3.3 Coberto, mas dispensável nesta implementação

`nowait` **é coberto** em A08, pp. 9–13, e para `target` em A11, p. 18. `depend` **é coberto** em A13, p. 23. `simd` aparece em A13, pp. 24–25. `if` para offloading aparece em A13, p. 22. Não serão necessários para o objetivo de código simples: manteremos passos síncronos, sem pipeline assíncrono e sem escolher CPU silenciosamente para problemas pequenos.

`critical`, `atomic`, reduções, locks, tarefas e seções também existem nas aulas, mas não são necessários para atualizar células independentes lendo exclusivamente a geração anterior. MPI, CUDA, NPP, CUB, NVSHMEM, NCCL e ferramentas de profiling são conteúdos reais dos PDFs; ficam fora desta implementação por escopo e simplicidade, não por ausência no material.

### 3.4 Requisitos autorizados pelo próprio projeto/prompt

O prompt pede explicitamente a matemática de Gray-Scott, double buffering, swap, argumentos de execução, CSV, arquivos binários, ferramentas de validação e comandos genéricos Linux/SSH. Esses itens não devem ser apresentados como técnicas OpenMP extraídas de um slide quando não são.

- **Ata, p. 1:** duas gerações de matrizes, dependência do passo anterior, semente 42, perturbação central, três grades e 500 passos iniciais.
- **Prompt, REQUISITOS DO PROJETO:** troca dos buffers, contrato de saída e ferramentas auxiliares; parâmetros provisórios quando faltarem definições do grupo.
- **Prompt, TAREFA DO VINÍCIUS, itens 3–7:** configuração, tempos, diagnóstico de dispositivo, saída e documentação.
- **Prompt, AMBIENTE DE EXECUÇÃO:** scripts com valores do cluster em placeholders e separação entre comandos dos PDFs e comandos genéricos.

Essa autorização permite implementar o suporte comum básico pedido, documentando o que não é ensinado especificamente nos PDFs. Não autoriza importar novas técnicas de offloading ou inventar configurações do NPAD.

## 4. NÃO COBERTO

| Lacuna ou limite | Evidência/escopo da ausência | Alternativa simples ou encaminhamento |
| --- | --- | --- |
| `declare mapper`, `requires unified_shared_memory`, `is_device_ptr`, `use_device_ptr` e rotinas `omp_target_alloc/memcpy` | Não localizados no texto ou nos exemplos reconhecidos das aulas. A10, p. 39, menciona memória unificada conceitualmente, sem ensinar essas construções OpenMP. | Não usar; trabalhar com `map`, arrays simples e `target data`. |
| `declare target` para funções chamadas no dispositivo | Não localizado nos PDFs fornecidos. | Manter o cálculo da célula diretamente no laço `target`, sem função auxiliar de dispositivo que exija essa diretiva. Funções de inicialização/gravação ficam no host. |
| `omp_is_initial_device()`, `omp_get_initial_device()` e `OMP_TARGET_OFFLOAD=MANDATORY` | Não localizados; o prompt apenas os dá como exemplos condicionais, sem torná-los conteúdo das aulas. | Usar as consultas efetivamente mostradas em A13, pp. 26–28. Comparar o identificador retornado no host e dentro de `target`; se não houver evidência de execução em dispositivo distinto, não registrar o ensaio como GPU. Validar esse diagnóstico no compilador do NPAD. |
| Nome comercial da GPU via API OpenMP | A13, p. 30, explicita a limitação das consultas OpenMP; A16 mostra a alternativa CUDA. | Registrar ID OpenMP e metadados informados pelo ambiente/usuário. Não adicionar dependência CUDA só para obter o nome. Nome desconhecido deve permanecer explícito, nunca ser inferido de `sm_80`. |
| Cronometragem pura do kernel e do DMA, sem overhead | As aulas mostram relógio de host e diretivas de dados, mas não um método OpenMP para isolar apenas tempo físico de kernel/cópia na GPU. | Medir intervalos síncronos de host, descrevendo lançamento, gerenciamento de mapas, alocação/liberação e sincronização incluídos. Não chamar a diferença de dois relógios de “tempo puro de DMA”. |
| Separação automática H2D/D2H dentro de uma única construção `target map(...)` | Não há API de temporização por fase desse mapeamento nos PDFs. | Delimitar as fases com `target data` e/ou operações explícitas ensinadas. Se uma fase não for isolada, reportar `NA` e o tempo agregado, nunca inventar divisão ou escrever zero como se tivesse sido medido. |
| Exemplo completo de swap de ponteiros com mapas persistentes | A13 ensina persistência, mas não esse caso; o swap é exigido pelo prompt. | Preservar referências às alocações originais, trocar apenas os papéis de leitura/escrita e recuperar o buffer realmente final. Testar quantidade par e ímpar de passos no NPAD. Não copiar de volta os dois pares de campos só para contornar a paridade. |
| Parâmetros e discretização específicos de Gray-Scott | Os PDFs de aula não fornecem o modelo completo; a ata deixa coeficientes e contorno a definir. | Seguir o código CUDA atual como contrato provisório de compatibilidade, marcar valores como **A CONFIRMAR COM O GRUPO** e não alegar que foram ensinados em aula. |
| Contrato de binário, CSV, tolerância e portabilidade de `rand()` | São pedidos do prompt/decisões do grupo; não há especificação comum nos PDFs. | Documentar float de 32 bits, U seguido de V e ordem por linhas; reproduzir ordem e aritmética da inicialização CUDA; comparar estado inicial no mesmo ambiente. Tolerância deve ser acordada, não deduzida da semente. |
| Gerenciador de filas do NPAD e comandos de submissão/consulta/cancelamento | As aulas citam experimentos no NPAD, mas não mostram um roteiro com `sbatch`, `srun`, `squeue`, `scancel`, `sinfo`, `#SBATCH` ou solicitação de GPU. | Deixar o invólucro de submissão em placeholders. Não declarar que o material confirma Slurm, partição ou sintaxe de recurso. O laço dos experimentos pode ser preparado para execução em uma alocação obtida pelo usuário. |
| Módulos instalados, carregamento e configuração do compilador GPU | Há exemplos de flags em A11, p. 26, e `module spider` para TAU em A22, p. 19; não há um módulo GPU prescrito, sequência `module load` ou garantia de disponibilidade. | Consulta com `module spider`; `MODULO_COMPILADOR`, `COMPILADOR`, `FLAGS_OFFLOAD` e comando de carregamento ficam pendentes. Não reutilizar o nome de um módulo TAU como compilador. |
| Descoberta de GPUs/nós, `nvidia-smi` e hostname do job | Não localizados como procedimentos operacionais nos PDFs. O prompt solicita esses diagnósticos condicionalmente. | Identificar como operação de ambiente fora das aulas e manter os comandos específicos pendentes quando necessário. Usar ID OpenMP no programa; não consultar o host de login para presumir a GPU do job. |
| SSH, transferência e sincronização do projeto | Não ensinados passo a passo nos PDFs. O prompt permite que sejam marcados como genéricos de Linux/SSH. | Documentar `ssh`, Git e cópia de arquivos como comandos genéricos, com usuário/host/caminhos em placeholders; não atribuir esses comandos a uma aula. |
| Instalação e uso detalhado de profilers | A22 apresenta conceitos/ferramentas e exemplos parciais, sem fluxo completo para esta aplicação. | Começar com `omp_get_wtime` e CSV. Não tornar PaScal/TAU requisito de compilação. |

### Consequência para os scripts do NPAD

O roteiro poderá descrever descoberta, compilação, teste curto, três grades e coleta de saídas, mas **não poderá ser anunciado como submissão pronta para o NPAD** enquanto faltarem a configuração e o procedimento do cluster. O próprio prompt manda usar placeholders nesses casos. Esta é uma limitação operacional do material fornecido, não uma limitação para escrever o núcleo OpenMP GPU.

## 5. Compatibilidade com a versão CUDA atual

Foi lido `cuda/gray_scott_cuda.cu`, que atualmente concentra a implementação da Cecília. A pasta CUDA não possui mais a estrutura extraída anteriormente do ZIP. Não foram encontrados `common/params.h`, `tools/ref_seq.c` ou `tools/compare_fields.c` entre os arquivos de implementação fora de `documents/` e `tmp/`.

**Referência examinada:** SHA-256 de `cuda/gray_scott_cuda.cu`: `0f759410508e8f205718298406b01a72d3c1a4888fee881e9d629229c344ade6`. O arquivo não foi modificado.

| Aspecto | Contrato observado no CUDA que a versão OpenMP deve acompanhar |
| --- | --- |
| Precisão e organização | `float`; índice `y * N + x`; U e V em planos consecutivos. |
| Difusão/reação | `Du=0.16f`, `Dv=0.08f`, `F=0.035f`, `k=0.060f`, `dt=1.0f`. |
| Laplaciano | Quatro vizinhos com peso 1 e centro com peso -4, usando geração anterior. |
| Contorno | Periódico por padrão (`GS_PERIODIC=1`); alternativa existente replica a célula da borda. |
| Fundo | U=1, V=0. |
| Centro | Lado `max(1, (int)(N * 0.10f))`; início `(N - lado)/2`; U=0.50, V=0.25. |
| Ruído | Semente 42; dois `rand()` por célula central, primeiro U e depois V; amplitude 0.01; percorrer linhas e depois colunas. Reproduzir também as conversões para `float`. |
| Evolução | Euler explícito; `reaction = U * V * V`; saída em buffers diferentes dos usados para leitura. |
| Saída | Sem cabeçalho: `N*N` floats de U, depois `N*N` de V; tamanho esperado `8*N*N` bytes em ambiente com float de 32 bits. |
| Medição CUDA | Relógio no host; total começa antes da primeira H2D e termina após D2H; inicialização, alocação prévia e escrita em disco ficam fora. A fase dos kernels inclui lançamentos/sincronizações. |

Os valores físicos e detalhes numéricos acima continuam **A CONFIRMAR COM O GRUPO**. A ata não os fixa; a proposta é preservá-los para compatibilidade com o código existente, sem trocar por outros valores “clássicos”.

O programa CUDA permite executar um teste curto com grade 32 e 3 passos. Os testes oficiais permanecem 512, 1024 e 2048 com 500 passos. Um comparador/referência auxiliar em `openmp-gpu/tools/` atenderá apenas à validação dessa parte, sem substituir a versão sequencial oficial de Matheus. Antes de criar qualquer ferramenta, verificar novamente se os colegas já adicionaram uma equivalente.

## 6. Desenho proposto para aprovação

### Código simples de explicar

1. Um fonte C em `openmp-gpu/omp_gpu/gray_scott_omp_gpu.c`, com as duas variantes usando a mesma fórmula, inicialização e configuração de equipes.
2. Um `common/params.h` local com os valores do CUDA, preservando a semente e anotando as decisões pendentes. Não alterar arquivos dos colegas.
3. Dois laços sobre a grade com `collapse(2)`; temporários declarados dentro da iteração, leitura dos campos atuais e escrita nos auxiliares.
4. Um passo por região `target teams distribute parallel for`, síncrono. Não acrescentar `atomic`, locks, tarefas ou comunicação MPI.
5. Swap no host entre passos, preservando as alocações e os mapas. Escrita do resultado apenas depois da transferência final.
6. Diagnósticos fora do CSV; CSV com os campos pedidos e identificação/metadados disponíveis. Verificação explícita de dispositivo antes de aceitar resultados como GPU.

### Comparação de dados

| Aspecto | Base | Otimizada |
| --- | --- | --- |
| Cálculo e estados iniciais | Iguais à otimizada | Iguais à base |
| Vida do mapeamento | Uma iteração | Todo o laço temporal |
| Campos iniciais H2D | Em cada passo | Uma fase inicial |
| Auxiliares | Alocados sem copiar lixo do host | Alocados com `map(alloc:)` e mantidos na GPU |
| Campos finais D2H | Em cada passo | Uma fase final, somente o par de campos correto |
| Conceito a apresentar | Custo de transferências repetidas | Reutilização dos dados residentes |
| Referência principal | A11, pp. 13–17; A13, pp. 8, 32 | A13, pp. 9–21, 32 |

**Plano de medição:** preferir uma região `target data` por passo na base e uma região ao redor do laço inteiro na otimizada. Delimitar entrada, computação e saída com o relógio do host e usar `target update from` para recuperar explicitamente o buffer final quando necessário. O intervalo H2D poderá incluir criação de mapas/alocações; D2H e encerramento precisam ter seus limites documentados. Se for mais claro usar `target enter/exit data`, essa alternativa também está coberta. Não prometer o mesmo limite de temporização do CUDA sem registrar o que cada intervalo inclui.

Para 500 passos, a base tem 500 fases de ida e 500 de volta dos campos; a otimizada tem uma fase de ida e uma de volta. Cada fase pode conter mais de uma cópia física (U e V). Não confundir “uma fase de transferência” com uma única operação de barramento, nem incluir consultas escalares de diagnóstico nessa contagem de campos.

### Validação após a aprovação

- Conferir igualdade do estado inicial com o contrato CUDA, sem confundir mesma semente com garantia de igualdade entre bibliotecas C diferentes.
- Preparar teste de fumaça pequeno, como 32 × 32 e 3 passos, e checar também 1 e 2 passos para detectar problemas de troca de buffers/paridade.
- Comparar base, otimizada e referência auxiliar, depois cruzar com CUDA e com a referência oficial quando disponível.
- Validar tamanho do binário, campos U/V e erros absolutos/relativos; a tolerância é pendência do grupo. Falhas e valores não finitos não devem passar na validação.
- No NPAD, confirmar execução em dispositivo antes dos experimentos maiores; executar as mesmas grades/passos/configuração para comparar transferências.
- Não executar GPU localmente, não inventar resultados e não declarar validação numérica real antes dos ensaios no NPAD.

## 7. Ponto de aprovação exigido pelo prompt

O arquivo `documents/prompt.md`, em **ORDEM DE TRABALHO**, item 1, determina:

> “Ler todos os PDFs e gerar docs/INVENTARIO_AULAS_OMP_GPU.md. Mostre-me um resumo do que é PERMITIDO e do que é NÃO COBERTO e PARE aqui até eu aprovar.”

Por isso, esta entrega contém o inventário e o desenho proposto. Ainda não foram criados o fonte OpenMP, ferramentas de referência/comparação, scripts de execução ou documentação que afirme uma implementação concluída.

A próxima etapa, após aprovação, é implementar as duas variantes e as ferramentas simples dentro de `openmp-gpu/`, usando os recursos acima, compatibilidade provisória com CUDA e placeholders explícitos para a operação do NPAD.
