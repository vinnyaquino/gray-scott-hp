# Versão sequencial

**Responsável:** Matheus Costa Vidal.

Implementação de referência do modelo Gray–Scott em C11 e float32. A evolução usa Euler explícito, laplaciano de cinco pontos, contorno periódico e dois buffers por campo. Os parâmetros padrão são Du = 0,16, Dv = 0,08, F = 0,035, k = 0,060 e dt = 1. A inicialização usa semente 42 e uma perturbação central de lado `floor(N/10)`.

## Compilação e execução

Na pasta `sequencial/`, compile com GCC e execute a simulação:

```sh
gcc -std=c11 -O3 -ffp-contract=off -Wall -Wextra -Wpedantic gray_scott_seq.c -lm -o gray_scott_seq
./gray_scott_seq --size 512 --steps 500 --output final.bin --csv tempo.csv
```

Use `./gray_scott_seq --help` para consultar as opções. `--save-initial inicial.bin` salva o estado inicial e `--input inicial.bin` permite reutilizá-lo. O arquivo binário guarda U seguido de V em float32 little-endian, em ordem de linhas e sem cabeçalho.

## Comparação de campos

Com Python 3 e NumPy, compare a saída gerada acima com a versão OpenMP GPU que o grupo publicou:

```sh
python3 scripts/compare.py final.bin \
  ../openmp-gpu/resultados/resultados_2320412/N512_p500_otimizada.bin \
  --size 512 --atol 1e-5
```

O comparador informa o erro absoluto máximo de U e V e rejeita arquivos com tamanho incompatível ou valores não finitos. A comparação é aprovada quando ambos os erros ficam dentro da tolerância.

## Resultados no NPAD

O job [2317334](resultados/sacct-seq-2317334.txt) concluiu com um núcleo Intel Xeon E5-2698 v3. As medianas de cinco execuções de 500 passos foram 2,202556 s (512²), 8,800823 s (1024²) e 34,675531 s (2048²). A medição abrange a evolução dos campos. Consulte as [15 amostras](resultados/amostras.csv).

As 18 comparações com as versões MPI+OpenMP, OpenMP GPU e CUDA passaram nas três grades. O maior erro absoluto foi 2,14577 × 10⁻⁶. O [relatório](resultados/RELATORIO.md) detalha os experimentos e aponta para os resultados de cada versão.
