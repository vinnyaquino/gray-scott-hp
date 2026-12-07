/* Parte de Vinicius Aquino. Referencias completas em docs/INVENTARIO_AULAS_OMP_GPU.md.
 * Compile no NPAD com OpenMP offloading; veja README_OMP_GPU.md. */
#include <omp.h>
#include <string.h>
#include "../common/host.h"

typedef struct {
    double kernel, h2d, d2h, total;
} Times;

/* Aula 13, pp. 26-30: consultas de dispositivos. Nenhuma API CUDA.
 * Comparar IDs evita presumir um numero fixo para o host. */
static int check_device(void)
{
    int count = omp_get_num_devices();
    /* Os parenteses tambem impedem uma declaracao implicita em compiladores
     * antigos: omp.h precisa declarar a funcao ensinada na Aula 13, p. 27. */
    int host = (omp_get_device_num)();
    int selected = omp_get_default_device();
    int actual = host;
    fprintf(stderr, "OpenMP: dispositivos=%d, host=%d, selecionado=%d\n",
            count, host, selected);
    if (count < 1 || selected < 0 || selected >= count) {
        fprintf(stderr, "Nenhum dispositivo de offloading selecionado. Execucao cancelada.\n");
        return -1;
    }
    #pragma omp target device(selected) map(from:actual)
    {
        actual = (omp_get_device_num)();
    }
    fprintf(stderr, "Regiao target executada no dispositivo %d\n", actual);
    if (actual == host || actual != selected) {
        fprintf(stderr, "Offloading nao confirmado; nao gerar resultados como GPU.\n");
        return -1;
    }
    return selected;
}

/* Funcao HOST que lanca o target; o corpo do calculo esta dentro do laço.
 * Aula 11, pp. 19-25: teams/distribute/parallel for e limites configuraveis.
 * Aula 10, p. 20: collapse(2). Aula 13, pp. 4, 9-21: reutilizar mapas.
 * map(alloc:) encontra as alocacoes ja mapeadas por run_block: nao copia campos. */
static void step_gpu(float *u, float *v, float *next_u, float *next_v,
                     int n, size_t count, int teams, int threads,
                     int device)
{
    #pragma omp target teams distribute parallel for collapse(2) \
        num_teams(teams) thread_limit(threads) device(device) \
        map(alloc:u[0:count],v[0:count],next_u[0:count],next_v[0:count])
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            int xl = x > 0 ? x - 1 : (GS_PERIODIC ? n - 1 : 0);
            int xr = x < n - 1 ? x + 1 : (GS_PERIODIC ? 0 : n - 1);
            int yu = y > 0 ? y - 1 : (GS_PERIODIC ? n - 1 : 0);
            int yd = y < n - 1 ? y + 1 : (GS_PERIODIC ? 0 : n - 1);
            size_t row = (size_t)y * n;
            size_t i = row + x;
            size_t left = row + xl, right = row + xr;
            size_t up = (size_t)yu * n + x, down = (size_t)yd * n + x;

            /* Ata, p. 1: ler somente a geracao atual; escrever na auxiliar.
             * Formula/ordem das operacoes iguais ao CUDA (contrato do grupo). */
            float a = u[i], b = v[i];
            float lap_u = GS_NEIGHBOR_WEIGHT * (u[left] + u[right] + u[up] + u[down])
                          - GS_CENTER_WEIGHT * a;
            float lap_v = GS_NEIGHBOR_WEIGHT * (v[left] + v[right] + v[up] + v[down])
                          - GS_CENTER_WEIGHT * b;
            float reaction = a * b * b;
            next_u[i] = a + GS_DT * (GS_DU * lap_u - reaction + GS_FEED * (1.0f - a));
            next_v[i] = b + GS_DT * (GS_DV * lap_v + reaction - (GS_FEED + GS_KILL) * b);
        }
    }
    /* Sem nowait: target termina antes do proximo passo (Aula 11, p. 18). */
}

/* Base chama este bloco com 1 passo, repetidamente.
 * Otimizada chama uma unica vez com todos os passos.
 * Aula 13, pp. 9-21: persistencia, auxiliares alloc e update final.
 * Aula 05, p. 39 / Aula 07, p. 12: relogio no host. */
static void run_block(float *u0, float *v0, float *u1, float *v1,
                      int n, size_t count, int steps, int teams, int threads,
                      int device, Times *time)
{
    /* Os ponteiros originais nunca mudam; apenas os papeis de leitura/escrita. */
    float *u = u0, *v = v0, *next_u = u1, *next_v = v1;
    double start = omp_get_wtime();
    double after_kernel = start;
    #pragma omp target data device(device) map(to:u0[0:count],v0[0:count]) \
        map(alloc:u1[0:count],v1[0:count])
    {
        double after_h2d = omp_get_wtime();
        time->h2d += after_h2d - start;
        for (int step = 0; step < steps; ++step) {
            step_gpu(u, v, next_u, next_v, n, count, teams, threads, device);
            /* Double buffering pedido no prompt/ata: sem copia de matrizes. */
            float *tmp = u; u = next_u; next_u = tmp;
            tmp = v; v = next_v; next_v = tmp;
        }
        after_kernel = omp_get_wtime();
        time->kernel += after_kernel - after_h2d;
        /* So o par final, inclusive quando o numero de passos e impar. */
        #pragma omp target update device(device) from(u[0:count],v[0:count])
    }
    /* Inclui copia final e encerramento dos mapas. */
    time->d2h += omp_get_wtime() - after_kernel;
}

/* CSV e metadados pedidos pelo prompt: aspas escapadas, sem quebrar a linha. */
static void csv_text(const char *text)
{
    putchar('"');
    if (!text || !*text)
        text = "nao_informado";
    for (; *text; ++text) {
        if (*text == '"') putchar('"');
        putchar(*text == '\n' || *text == '\r' ? ' ' : *text);
    }
    putchar('"');
}

int main(int argc, char **argv)
{
    int n, steps, teams = 128, threads = 128;
    size_t count;
    if ((argc != 5 && argc != 7) ||
        (strcmp(argv[1], "base") && strcmp(argv[1], "otimizada")) ||
        !read_int(argv[2], 1, &n) || !read_int(argv[3], 1, &steps) ||
        (argc == 7 && (!read_int(argv[5], 1, &teams) || !read_int(argv[6], 1, &threads))) ||
        !field_count(n, &count)) {
        fprintf(stderr, "Uso: %s base|otimizada N passos saida.bin [teams threads]\n", argv[0]);
        return 2;
    }
    int device = check_device();
    if (device < 0)
        return 1;

    /* Aula 13, pp. 19-21: malloc/free no host. */
    float *u0 = malloc(count * sizeof(float)), *v0 = malloc(count * sizeof(float));
    float *u1 = malloc(count * sizeof(float)), *v1 = malloc(count * sizeof(float));
    if (!u0 || !v0 || !u1 || !v1) {
        fprintf(stderr, "Memoria insuficiente.\n");
        free(u0); free(v0); free(u1); free(v1);
        return 1;
    }
    init_fields(u0, v0, n);
    Times time = {0, 0, 0, 0};
    double start = omp_get_wtime();
    if (strcmp(argv[1], "otimizada") == 0) {
        run_block(u0, v0, u1, v1, n, count, steps, teams, threads, device, &time);
    } else {
        float *u = u0, *v = v0, *next_u = u1, *next_v = v1;
        for (int step = 0; step < steps; ++step) {
            run_block(u, v, next_u, next_v, n, count, 1, teams, threads, device, &time);
            float *tmp = u; u = next_u; next_u = tmp;
            tmp = v; v = next_v; next_v = tmp;
        }
    }
    time.total = omp_get_wtime() - start;

    int ok = write_fields(argv[4], steps % 2 ? u1 : u0, steps % 2 ? v1 : v0, count);
    if (ok) {
        puts("versao,N,passos,teams,threads,t_kernel,t_h2d,t_d2h,t_total,device,gpu,no");
        printf("%s,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%d,", argv[1], n, steps,
               teams, threads, time.kernel, time.h2d, time.d2h, time.total, device);
        csv_text(getenv("GS_GPU")); putchar(',');
        csv_text(getenv("GS_NO")); putchar('\n');
    }
    free(u0); free(v0); free(u1); free(v1);
    return ok ? 0 : 1;
}
