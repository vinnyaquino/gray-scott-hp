# Gray-Scott — Computação de Alto Desempenho

Projeto final da disciplina **IMD1116 — Computação de Alto Desempenho**, ministrada pela professora Carla Santana, no IMD/UFRN.

O projeto implementará o modelo de reação-difusão **Gray-Scott** em C ou C++, comparando uma versão sequencial com três abordagens paralelas em CPU e GPU. A organização e as responsabilidades seguem a ata da primeira reunião, de 16/10/2026.

**Estado atual:** estrutura inicial do repositório. As implementações e os comandos de compilação e execução serão adicionados pelos responsáveis em suas respectivas pastas.

## Problema

Duas matrizes de ponto flutuante representam as concentrações das substâncias **U** e **V** em uma grade bidimensional. A cada passo de tempo, as concentrações evoluem por difusão e reação, com termos de alimentação e remoção, podendo formar padrões como manchas e listras.

O problema se adapta ao paradigma **Bulk Synchronous Parallel (BSP)**: a atualização de uma célula depende do estado anterior e das células vizinhas. Na versão híbrida, a grade será dividida em faixas entre processos MPI, com troca das linhas de fronteira (*halos*) de U e V a cada iteração. Threads OpenMP atualizarão as células de cada região, utilizando matrizes auxiliares para evitar dependências de escrita.

## Versões e responsáveis

| Diretório | Versão | Responsável |
| --- | --- | --- |
| [`sequencial/`](sequencial/) | Sequencial em C/C++ (baseline) | Matheus Costa Vidal |
| [`mpi-openmp/`](mpi-openmp/) | Híbrida MPI + OpenMP em CPU | Juan Pablo Hortencio Ferreira |
| [`openmp-gpu/`](openmp-gpu/) | OpenMP em GPU (offloading) | Vinicius Aquino de Melo |
| [`cuda/`](cuda/) | Paralela com CUDA | Maria Cecília Medeiros Silva |

```text
Projeto/
├── README.md
├── .gitignore
├── sequencial/
│   └── README.md
├── mpi-openmp/
│   └── README.md
├── openmp-gpu/
│   └── README.md
├── cuda/
│   └── README.md
└── documents/          # Referências locais; ignoradas pelo Git
```

Cada integrante deve adicionar o código, os scripts de compilação e as instruções de uso dentro da pasta da sua versão. Matheus também coordenará os experimentos no NPAD, a padronização das medições, a validação entre versões e os gráficos de desempenho.

## Configuração dos experimentos

Proposta inicial registrada na ata:

| Item | Configuração |
| --- | --- |
| Linguagem | C ou C++ |
| Dados | Matrizes de concentração U e V em ponto flutuante |
| Grades | 512 × 512, 1024 × 1024 e 2048 × 2048 |
| Inicialização | Semente fixa **42** e perturbação na região central |
| Passos de tempo | Inicialmente **500** por execução |
| Ambiente de experimentação | NPAD |
| Validação | Comparação dos campos finais de U e V com tolerância numérica a definir |

Os coeficientes de difusão, as taxas de alimentação e remoção, o passo temporal e as condições de contorno **ainda serão definidos pelo grupo**. Também será necessário padronizar a precisão numérica, o cálculo do laplaciano, o gerador aleatório e os detalhes da perturbação inicial para reproduzir o mesmo estado nas quatro versões.

Em cada comparação, todas as implementações deverão usar os mesmos estados iniciais e parâmetros físicos e numéricos. A configuração poderá ser ajustada após testes preliminares, mantendo a equivalência e a reprodutibilidade das medições.

## Avaliação e validação

- Comparar os campos finais de U e V com a versão sequencial antes de avaliar desempenho.
- Medir tempo de execução, speedup e eficiência, registrando a configuração de recursos utilizada.
- Avaliar escalabilidade forte (problema fixo, mais recursos) e fraca (problema crescendo proporcionalmente aos recursos).
- Variar o número de processos MPI e de threads OpenMP, além dos tamanhos de entrada.
- Analisar comunicação MPI, balanceamento de carga e transferências entre CPU e GPU.
- Comparar diretamente correção e desempenho das versões OpenMP GPU e CUDA.

Como convenção de trabalho, cada medição deverá registrar hardware, compilador e opções de compilação, parâmetros da simulação, recursos utilizados e o trecho cronometrado. Para escalabilidade fraca, o grupo deverá definir os tamanhos adicionais necessários à proporção entre problema e recursos.

## Como contribuir

1. Atualize sua cópia e crie uma branch para a tarefa:

   ```bash
   git switch main
   git pull --ff-only
   git switch -c feat/nome-da-tarefa
   ```

2. Adicione a implementação na pasta correspondente e atualize o README dessa versão com dependências, compilação, execução e validação.
3. Compile e valide a mudança com as mesmas condições acordadas pelo grupo.
4. Adicione os arquivos alterados, faça um commit e envie a branch:

   ```bash
   git add caminho/dos/arquivos
   git commit -m "Adiciona implementação da versão"
   git push -u origin feat/nome-da-tarefa
   ```

5. Abra um pull request para revisão e integração na `main`.

Os nomes de branch e caminhos nos exemplos devem ser substituídos pelos da sua tarefa. Os comandos que acessam `origin` pressupõem que o remoto GitHub esteja configurado.

## Documentos e arquivos gerados

As referências locais são `documents/Projeto_Final.pptx.pdf` e `documents/Ata_Reuniao_1_Gray_Scott.pdf`. A pasta `/documents/` está ignorada e não será incluída em clones do repositório; os documentos devem ser compartilhados separadamente pelo grupo.

O `.gitignore` também exclui artefatos de compilação, perfis de desempenho, arquivos temporários, configurações locais de editores e arquivos `.env`. Use `output/` para saídas geradas. Resultados consolidados e gráficos que devam fazer parte da entrega precisam ser salvos fora das pastas ignoradas.
