# Versão OpenMP GPU

**Responsável:** Vinicius Aquino de Melo.

Implementação do modelo Gray-Scott em C ou C++ com execução em GPU por offloading OpenMP.

## Escopo

- Utilizar diretivas `target`, `map` e `target data` para executar as atualizações na GPU.
- Otimizar a permanência das matrizes no dispositivo e reduzir transferências desnecessárias entre CPU e GPU.
- Verificar que a execução utiliza a GPU no ambiente de testes.
- Validar os campos finais contra a versão sequencial e comparar correção e desempenho com CUDA.

## Entrega nesta pasta

Adicionar os fontes, os requisitos do compilador com suporte a offloading e da GPU, o procedimento de compilação e os comandos de execução. Documentar a verificação do dispositivo, a validação e a medição de transferências.

**Estado:** implementação a adicionar. Ainda não há comandos de compilação ou execução.

Consulte as [especificações comuns](../README.md#configuração-dos-experimentos) antes de implementar.
