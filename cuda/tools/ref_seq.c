/* Utilitário sequencial de teste local. O baseline oficial é do Matheus. */
#include "../common/host.h"
#include "../common/model.h"

int main(int argc, char **argv)
{
    int n, steps;
    size_t count;
    if (argc != 4 || !parse_positive(argv[1], &n) ||
        !parse_positive(argv[2], &steps) || !field_count(n, &count)) {
        fprintf(stderr, "Uso: %s N passos saida.bin\n", argv[0]);
        return EXIT_FAILURE;
    }

    float *u = malloc(count * sizeof(*u));
    float *v = malloc(count * sizeof(*v));
    float *next_u = malloc(count * sizeof(*next_u));
    float *next_v = malloc(count * sizeof(*next_v));
    int status = EXIT_FAILURE;
    if (u && v && next_u && next_v) {
        init_fields(u, v, n);
        /* Ata, p. 1: todas as células leem a geração anterior. */
        for (int step = 0; step < steps; ++step) {
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x)
                    update_cell(u, v, next_u, next_v, n, x, y);
            float *previous_u = u;
            float *previous_v = v;
            u = next_u;
            v = next_v;
            next_u = previous_u;
            next_v = previous_v;
        }
        if (write_fields(argv[3], u, v, count))
            status = EXIT_SUCCESS;
    } else {
        fprintf(stderr, "Memória insuficiente para a grade.\n");
    }
    free(u);
    free(v);
    free(next_u);
    free(next_v);
    return status;
}
