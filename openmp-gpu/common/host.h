#ifndef GS_HOST_H
#define GS_HOST_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "params.h"

/* Suporte C comum pedido pelo prompt; nao e uma tecnica de offloading. */
static inline int read_int(const char *text, int minimum, int *value)
{
    char *end;
    errno = 0;
    long parsed = strtol(text, &end, 10);
    if (errno || end == text || *end || parsed < minimum || parsed > INT_MAX)
        return 0;
    *value = (int)parsed;
    return 1;
}

static inline int field_count(int n, size_t *count)
{
    if (n < 1 || sizeof(float) != 4)
        return 0;
    size_t side = (size_t)n;
    if (side > SIZE_MAX / sizeof(float) / 4 / side)
        return 0;
    *count = side * side;
    return 1;
}

/* Ata, p. 1. Inicializacao reutilizada do CUDA da Cecilia, sem mudar
 * a ordem de rand(), as conversoes ou os limites da regiao central.
 * Mesma semente so garante igualdade usando a mesma implementacao de rand(). */
static inline void init_fields(float *u, float *v, int n)
{
    int width = (int)(n * GS_CENTER_FRACTION);
    if (width < 1)
        width = 1;
    const int first = (n - width) / 2;
    const int last = first + width;
    srand(GS_SEED);
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const size_t i = (size_t)y * n + x;
            u[i] = GS_BACKGROUND_U;
            v[i] = GS_BACKGROUND_V;
            if (x >= first && x < last && y >= first && y < last) {
                const float noise_u = 2.0f * ((float)rand() / RAND_MAX) - 1.0f;
                const float noise_v = 2.0f * ((float)rand() / RAND_MAX) - 1.0f;
                u[i] = GS_CENTER_U + GS_NOISE * noise_u;
                v[i] = GS_CENTER_V + GS_NOISE * noise_v;
            }
        }
    }
}

/* Contrato do prompt/CUDA: U seguido de V, floats de 32 bits, sem cabecalho. */
static inline int write_fields(const char *path, const float *u,
                               const float *v, size_t count)
{
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        return 0;
    }
    int ok = fwrite(u, sizeof(*u), count, file) == count &&
             fwrite(v, sizeof(*v), count, file) == count;
    if (fclose(file) != 0)
        ok = 0;
    if (!ok)
        fprintf(stderr, "Falha ao gravar %s\n", path);
    return ok;
}

#endif
