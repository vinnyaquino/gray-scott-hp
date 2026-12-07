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
