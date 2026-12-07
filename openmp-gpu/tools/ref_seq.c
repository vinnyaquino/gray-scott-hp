/* Referencia AUXILIAR solicitada pelo prompt. Nao substitui a parte de Matheus.
 * Ata, p. 1: mesmos estados iniciais e geracoes separadas.
 * Parametros e formula: contrato provisorio do CUDA da Cecilia. */
#include "../common/host.h"

int main(int argc, char **argv)
{
    int n, steps;
    size_t count;
    if (argc != 4 || !read_int(argv[1], 1, &n) || !read_int(argv[2], 0, &steps) ||
        !field_count(n, &count)) {
        fprintf(stderr, "Uso: %s N passos saida.bin (passos=0 salva a inicializacao)\n", argv[0]);
        return 2;
    }
    float *u0 = malloc(count * sizeof(float)), *v0 = malloc(count * sizeof(float));
    float *u1 = malloc(count * sizeof(float)), *v1 = malloc(count * sizeof(float));
    if (!u0 || !v0 || !u1 || !v1) {
        fprintf(stderr, "Memoria insuficiente.\n");
        free(u0); free(v0); free(u1); free(v1);
        return 1;
    }
    init_fields(u0, v0, n);
    float *u = u0, *v = v0, *next_u = u1, *next_v = v1;
    for (int step = 0; step < steps; ++step) {
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                int xl = x - 1, xr = x + 1, yu = y - 1, yd = y + 1;
                if (xl < 0) xl = GS_PERIODIC ? n - 1 : 0;
                if (xr == n) xr = GS_PERIODIC ? 0 : n - 1;
                if (yu < 0) yu = GS_PERIODIC ? n - 1 : 0;
                if (yd == n) yd = GS_PERIODIC ? 0 : n - 1;
                size_t i = (size_t)y * n + x;
                float a = u[i], b = v[i];
                float lap_u = GS_NEIGHBOR_WEIGHT * (u[(size_t)y*n+xl] + u[(size_t)y*n+xr]
                              + u[(size_t)yu*n+x] + u[(size_t)yd*n+x]) - GS_CENTER_WEIGHT*a;
                float lap_v = GS_NEIGHBOR_WEIGHT * (v[(size_t)y*n+xl] + v[(size_t)y*n+xr]
                              + v[(size_t)yu*n+x] + v[(size_t)yd*n+x]) - GS_CENTER_WEIGHT*b;
                float reaction = a * b * b;
                next_u[i] = a + GS_DT * (GS_DU * lap_u - reaction + GS_FEED * (1.0f - a));
                next_v[i] = b + GS_DT * (GS_DV * lap_v + reaction - (GS_FEED + GS_KILL) * b);
            }
        }
        float *tmp = u; u = next_u; next_u = tmp;
        tmp = v; v = next_v; next_v = tmp;
    }
    int ok = write_fields(argv[3], u, v, count);
    free(u0); free(v0); free(u1); free(v1);
    return ok ? 0 : 1;
}
