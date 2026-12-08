#ifndef GRAY_SCOTT_COMUM_H
#define GRAY_SCOTT_COMUM_H

#include <stdint.h>

#define GS_DU      0.16f
#define GS_DV      0.08f
#define GS_F       0.035f
#define GS_K       0.060f
#define GS_DT      1.0f
#define GS_SEMENTE 42u
#define GS_RUIDO   0.01f
#define GS_RAND_MAX 2147483647

/* O rand() da glibc refeito aqui, para a condição inicial sair igual em qualquer sistema. */
typedef struct {
    uint32_t r[34];
    int pos;
} gs_rand_t;

static inline uint32_t gs_rand_prox(gs_rand_t *g)
{
    uint32_t novo = g->r[(g->pos + 3) % 34] + g->r[(g->pos + 31) % 34];
    g->r[g->pos] = novo;
    g->pos = (g->pos + 1) % 34;
    return novo >> 1;
}

static inline void gs_srand(gs_rand_t *g, uint32_t semente)
{
    int32_t r[34];
    r[0] = semente ? (int32_t)semente : 1;
    for (int i = 1; i < 31; i++) {
        int64_t hi = r[i - 1] / 127773, lo = r[i - 1] % 127773;
        int64_t w = 16807 * lo - 2836 * hi;
        r[i] = (int32_t)(w < 0 ? w + 2147483647 : w);
    }
    for (int i = 31; i < 34; i++)
        r[i] = r[i - 31];
    for (int i = 0; i < 34; i++)
        g->r[i] = (uint32_t)r[i];
    g->pos = 0;
    for (int i = 0; i < 310; i++)
        gs_rand_prox(g);
}

/* Ruído em [-1, 1], com as mesmas contas em float das outras versões. */
static inline float gs_ruido(gs_rand_t *g)
{
    return 2.0f * ((float)gs_rand_prox(g) / GS_RAND_MAX) - 1.0f;
}

/* Quadrado central com lado n/10. */
static inline void gs_quadrado(int n, int *ini, int *fim)
{
    int lado = n / 10 > 0 ? n / 10 : 1;
    *ini = (n - lado) / 2;
    *fim = *ini + lado;
}

/* A ordem da soma é a mesma da versão sequencial; mudar a ordem muda os últimos bits. */
static inline float gs_laplaciano(float c, float cima, float baixo, float esq, float dir)
{
    return esq + dir + cima + baixo - 4.0f * c;
}

static inline void gs_celula(float u, float v, float lap_u, float lap_v, float *u_novo, float *v_novo)
{
    const float uvv = u * v * v;
    *u_novo = u + GS_DT * (GS_DU * lap_u - uvv + GS_F * (1.0f - u));
    *v_novo = v + GS_DT * (GS_DV * lap_v + uvv - (GS_F + GS_K) * v);
}

#endif
