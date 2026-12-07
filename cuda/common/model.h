#ifndef GRAY_SCOTT_MODEL_H
#define GRAY_SCOTT_MODEL_H

#include <stddef.h>
#include "params.h"

/* Aula 14, pp. 26–29: qualificadores host/device. */
#ifdef __CUDACC__
#define GS_INLINE static __host__ __device__ inline
#else
#define GS_INLINE static inline
#endif

GS_INLINE int adjacent(int coord, int delta, int n)
{
    const int next = coord + delta;
    if (next < 0)
        return GS_PERIODIC ? n - 1 : 0;
    if (next == n)
        return GS_PERIODIC ? 0 : n - 1;
    return next;
}

/* Ata, p. 1: leitura do passo anterior e escrita nos buffers auxiliares.
 * Stencil de cinco pontos e integração explícita provisórios (prompt).
 */
GS_INLINE void update_cell(const float *u, const float *v, float *next_u,
                           float *next_v, int n, int x, int y)
{
    const size_t row = (size_t)y * n;
    const size_t i = row + x;
    const size_t left = row + adjacent(x, -1, n);
    const size_t right = row + adjacent(x, 1, n);
    const size_t up = (size_t)adjacent(y, -1, n) * n + x;
    const size_t down = (size_t)adjacent(y, 1, n) * n + x;
    const float a = u[i];
    const float b = v[i];
    const float lap_u = GS_NEIGHBOR_WEIGHT * (u[left] + u[right] + u[up] + u[down])
                        - GS_CENTER_WEIGHT * a;
    const float lap_v = GS_NEIGHBOR_WEIGHT * (v[left] + v[right] + v[up] + v[down])
                        - GS_CENTER_WEIGHT * b;
    const float reaction = a * b * b;
    next_u[i] = a + GS_DT * (GS_DU * lap_u - reaction + GS_FEED * (1.0f - a));
    next_v[i] = b + GS_DT * (GS_DV * lap_v + reaction - (GS_FEED + GS_KILL) * b);
}

#undef GS_INLINE
#endif
