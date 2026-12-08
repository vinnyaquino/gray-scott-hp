/* Gray-Scott - OpenMP GPU (Offloading)
 * Vinicius Aquino de Melo - IMD1116 / UFRN
 * Arquivo autocontido: parametros, host, GPU, referencia auxiliar, validacao.
 * NPAD A100: nvc -O2 -mp=gpu -gpu=cc80,nofma gray_scott_vinicius.c -o gray_scott -lm
 */
#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <sys/stat.h>

#ifndef GS_PARAMS_H
#define GS_PARAMS_H

/* Ata_Reuniao_1_Gray_Scott.pdf, p. 1: semente fixa. */
#define GS_SEED 42u

/* A CONFIRMAR COM O GRUPO: mesmos valores de cuda/gray_scott_cuda.cu.
 * Nao sao coeficientes definidos pelas aulas ou pela ata. */
#define GS_DU 0.16f
#define GS_DV 0.08f
#define GS_FEED 0.035f
#define GS_KILL 0.060f
#define GS_DT 1.0f
#define GS_BACKGROUND_U 1.0f
#define GS_BACKGROUND_V 0.0f
#define GS_CENTER_U 0.50f
#define GS_CENTER_V 0.25f
#define GS_CENTER_FRACTION 0.10f
#define GS_NOISE 0.01f
#define GS_CENTER_WEIGHT 4.0f
#define GS_NEIGHBOR_WEIGHT 1.0f
#define GS_PERIODIC 1 /* 1: periodico; 0: replica a celula da borda. */

#endif

#ifndef GS_HOST_H
#define GS_HOST_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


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

/* Parte de Vinicius Aquino. Referencias completas em docs/INVENTARIO_AULAS_OMP_GPU.md.
 * Compile no NPAD com OpenMP offloading; veja README_OMP_GPU.md. */
#include <omp.h>
#include <string.h>


typedef struct {
    double kernel, h2d, d2h, total;
} Times;

/* Verificacao do offloading real, sem API CUDA. */
static int check_device(void)
{
    int count = omp_get_num_devices();
    int selected = omp_get_default_device();
    int on_host = 1;
    fprintf(stderr, "OpenMP: dispositivos=%d, selecionado=%d\n", count, selected);
    if (count < 1 || selected < 0 || selected >= count) {
        fprintf(stderr, "Nenhum dispositivo GPU disponivel.\n");
        return -1;
    }
    #pragma omp target device(selected) map(from:on_host)
    { on_host = omp_is_initial_device(); }
    if (on_host) {
        fprintf(stderr, "Offloading nao confirmado.\n");
        return -1;
    }
    fprintf(stderr, "Regiao target executada na GPU %d\n", selected);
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

static int gpu_main(int argc, char **argv)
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

/* Referencia AUXILIAR solicitada pelo prompt. Nao substitui a parte de Matheus.
 * Ata, p. 1: mesmos estados iniciais e geracoes separadas.
 * Parametros e formula: contrato provisorio do CUDA da Cecilia. */


static int ref_main(int argc, char **argv)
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

/* Validacao solicitada pelo prompt/ata, pp. 1-2. Suporte C, sem offloading.
 * Leitura exata do contrato binario, erro por campo e rejeicao de NaN/Inf. */
#include <math.h>
#include <string.h>


static int compare_main(int argc, char **argv)
{
    int n;
    size_t count;
    char *end;
    if (argc != 5 || !read_int(argv[1], 1, &n) || !field_count(n, &count)) {
        fprintf(stderr, "Uso: %s N referencia.bin candidato.bin tolerancia_absoluta\n", argv[0]);
        return 2;
    }
    errno = 0;
    double tolerance = strtod(argv[4], &end);
    if (errno || end == argv[4] || *end || !isfinite(tolerance) || tolerance < 0) {
        fprintf(stderr, "Tolerancia invalida.\n");
        return 2;
    }
    FILE *reference = fopen(argv[2], "rb"), *candidate = fopen(argv[3], "rb");
    if (!reference || !candidate) {
        fprintf(stderr, "Nao foi possivel abrir os dois campos.\n");
        if (reference) fclose(reference);
        if (candidate) fclose(candidate);
        return 2;
    }
    double error[2] = {0, 0}, scale[2] = {0, 0};
    int invalid = 0;
    for (int field = 0; field < 2 && !invalid; ++field) {
        for (size_t i = 0; i < count; ++i) {
            float a, b;
            if (fread(&a, sizeof(a), 1, reference) != 1 ||
                fread(&b, sizeof(b), 1, candidate) != 1 || !isfinite(a) || !isfinite(b)) {
                invalid = 1;
                break;
            }
            double diff = fabs((double)a - (double)b);
            double magnitude = fabs((double)a);
            if (diff > error[field]) error[field] = diff;
            if (magnitude > scale[field]) scale[field] = magnitude;
        }
    }
    if (fgetc(reference) != EOF || fgetc(candidate) != EOF || ferror(reference) || ferror(candidate))
        invalid = 1;
    if (fclose(reference) != 0) invalid = 1;
    if (fclose(candidate) != 0) invalid = 1;
    if (invalid) {
        fprintf(stderr, "Arquivo truncado, com bytes extras, erro de leitura ou NaN/Inf.\n");
        return 2;
    }
    puts("campo,erro_absoluto_max,erro_relativo_global,tolerancia_absoluta,aprovado");
    for (int field = 0; field < 2; ++field) {
        double relative = scale[field] > 0 ? error[field] / scale[field] :
                          (error[field] == 0 ? 0 : INFINITY);
        printf("%c,%.9g,%.9g,%.9g,%d\n", field ? 'V' : 'U', error[field],
               relative, tolerance, error[field] <= tolerance);
    }
    return error[0] <= tolerance && error[1] <= tolerance ? 0 : 1;
}


/* Experimentos automaticos: os CSVs individuais preservam o formato original. */
static int capture(int (*fn)(int,char **), int argc, char **argv, const char *path)
{
    fflush(stdout);
    int saved = dup(STDOUT_FILENO);
    if (saved < 0) { perror("dup"); return 2; }
    FILE *out = fopen(path, "w");
    if (!out) { perror(path); close(saved); return 2; }
    if (dup2(fileno(out), STDOUT_FILENO) < 0) {
        perror("dup2"); fclose(out); close(saved); return 2;
    }
    int rc = fn(argc, argv);
    if (fflush(stdout) != 0) rc = 2;
    if (dup2(saved, STDOUT_FILENO) < 0) { perror("dup2"); exit(2); }
    close(saved);
    if (fclose(out) != 0) rc = 2;
    return rc;
}

static int experiment(int full, const char *dir)
{
    if (mkdir(dir, 0755) != 0) { perror(dir); return 2; }
    const int sizes[] = {512,1024,2048};
    const char *tol = getenv("GS_TOLERANCIA");
    if (!tol) tol = "0.00001";
    char n[16], steps[16], ref[4096], base[4096], opt[4096], csv[4096];
    if (strlen(dir) > 3900) return 2;
    for (int i=0;i<3;i++) {
        snprintf(n,sizeof n,"%d",full?sizes[i]:32);
        snprintf(steps,sizeof steps,"%d",full?500:i+1);
        snprintf(ref,sizeof ref,"%s/N%s_p%s_ref.bin",dir,n,steps);
        snprintf(base,sizeof base,"%s/N%s_p%s_base.bin",dir,n,steps);
        snprintf(opt,sizeof opt,"%s/N%s_p%s_otimizada.bin",dir,n,steps);
        char *r[]={"ref",n,steps,ref,NULL};
        if (ref_main(4,r)) return 1;
        char *names[]={"base","otimizada"};
        char *outputs[]={base,opt};
        for(int j=0;j<2;j++) {
            char *g[]={"gpu",names[j],n,steps,outputs[j],NULL};
            snprintf(csv,sizeof csv,"%s/N%s_p%s_%s.csv",dir,n,steps,names[j]);
            if(capture(gpu_main,5,g,csv)) return 1;
            char *c[]={"comparar",n,ref,outputs[j],(char*)tol,NULL};
            snprintf(csv,sizeof csv,"%s/N%s_p%s_ref_vs_%s.csv",dir,n,steps,names[j]);
            if(capture(compare_main,5,c,csv)) return 1;
        }
        char *c[]={"comparar",n,base,opt,(char*)tol,NULL};
        snprintf(csv,sizeof csv,"%s/N%s_p%s_base_vs_otimizada.csv",dir,n,steps);
        if(capture(compare_main,5,c,csv)) return 1;
        printf("Validado: N=%s passos=%s\n",n,steps);
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc>1) {
        if (!strcmp(argv[1],"base") || !strcmp(argv[1],"otimizada")) return gpu_main(argc,argv);
        if (!strcmp(argv[1],"ref")) return ref_main(argc-1,argv+1);
        if (!strcmp(argv[1],"comparar")) return compare_main(argc-1,argv+1);
        if (argc==3 && (!strcmp(argv[1],"fumaca") || !strcmp(argv[1],"completo")))
            return experiment(!strcmp(argv[1],"completo"),argv[2]);
    }
    fprintf(stderr,"Uso: %s fumaca|completo diretorio_novo\n"
        "  ou base|otimizada N passos saida.bin [teams threads]\n"
        "  ou ref N passos saida.bin\n"
        "  ou comparar N referencia.bin candidato.bin tolerancia\n",argv[0]);
    return 2;
}
