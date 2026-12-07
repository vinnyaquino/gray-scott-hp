#ifndef GRAY_SCOTT_HOST_H
#define GRAY_SCOTT_HOST_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "params.h"

static inline int parse_positive(const char *text, int *out)
{
    char *end;
    errno = 0;
    const long value = strtol(text, &end, 10);
    if (errno || end == text || *end || value < 1 || value > INT_MAX)
        return 0;
    *out = (int)value;
    return 1;
}

static inline int field_count(int n, size_t *count)
{
    const size_t side = (size_t)n;
    if (side > SIZE_MAX / sizeof(float) / side)
        return 0;
    *count = side * side;
    return 1;
}

/* Ata, p. 1: semente 42 e perturbação central compartilhada.
 * Gerador rand() e amplitude provisórios; usar a mesma inicialização do grupo.
 */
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

/* Contrato provisório do grupo: plano U seguido pelo plano V, ambos row-major. */
static inline int write_fields(const char *path, const float *u,
                               const float *v, size_t count)
{
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        return 0;
    }
    const int written = fwrite(u, sizeof(*u), count, file) == count &&
                        fwrite(v, sizeof(*v), count, file) == count;
    const int closed = fclose(file) == 0;
    if (!written || !closed)
        fprintf(stderr, "Falha ao gravar %s\n", path);
    return written && closed;
}

#endif
