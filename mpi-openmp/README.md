# Versão MPI + OpenMP (CPU)

**Responsável:** Juan Pablo Hortencio Ferreira.

Implementação híbrida do modelo Gray-Scott em C ou C++, distribuindo a grade entre processos MPI e paralelizando as atualizações locais com threads OpenMP.

## Escopo

- Dividir a grade em faixas entre os processos MPI.
- Trocar as linhas de fronteira (halos) de U e V a cada iteração.
- Atualizar as regiões locais com OpenMP e matrizes auxiliares, preservando a consistência entre passos.
- Avaliar diferentes quantidades de processos e threads, comunicação e balanceamento de carga.
- Validar os campos finais de U e V contra a versão sequencial.

## Entrega nesta pasta

Adicionar os fontes, as dependências MPI/OpenMP, o procedimento de compilação e os comandos de execução, indicando como configurar processos e threads. Incluir instruções de validação e medição.

**Estado:** implementação a adicionar. Ainda não há comandos de compilação ou execução.

Consulte as [especificações comuns](../README.md#configuração-dos-experimentos) antes de implementar.
