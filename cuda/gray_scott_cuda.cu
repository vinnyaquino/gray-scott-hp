// Compilar: nvcc -O2 -arch=sm_80 gray_scott_cuda.cu -o gray_scott
// Teste padrão: ./gray_scott
// Outra versão: ./gray_scott otimizada
// Tamanho e passos: ./gray_scott otimizada 512 500 otimizada.bin
// Saída binária: N*N floats de U seguidos por N*N floats de V, em ordem de linhas.
// Cada teste também salva o campo V em uma imagem BMP ao lado do binário.

#include <cuda_runtime.h>
#include <chrono>
#include <string>
#include <utility>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ata, p. 1: manter a mesma inicialização e os mesmos passos nas versões. */
#define GS_SEED 42u

/* A CONFIRMAR COM O GRUPO: parâmetros provisórios autorizados no prompt. */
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
#define GS_PERIODIC 1 /* 1 = periódica; 0 = replica a célula da borda. */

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

static bool write_image(const char *path, const float *v, int n)
{
    std::string image_path(path);
    if (image_path.size() >= 4 && image_path.compare(image_path.size() - 4, 4, ".bin") == 0)
        image_path.resize(image_path.size() - 4);
    image_path += ".bmp";

    const uint64_t stride = (3ull * n + 3) & ~3ull;
    const uint64_t file_size = 54 + stride * n;
    if (file_size > UINT32_MAX) {
        fprintf(stderr, "Imagem BMP grande demais: %s\n", image_path.c_str());
        return false;
    }

    // BMP de 24 bits com linhas de cima para baixo e preenchimento de 4 bytes.
    unsigned char header[54] = {'B', 'M'};
    const auto put_u32 = [&header](int offset, uint32_t value) {
        for (int i = 0; i < 4; ++i)
            header[offset + i] = (unsigned char)(value >> (8 * i));
    };
    put_u32(2, (uint32_t)file_size);
    put_u32(10, sizeof(header));
    put_u32(14, 40);
    put_u32(18, (uint32_t)n);
    put_u32(22, (uint32_t)(-n));
    header[26] = 1;
    header[28] = 24;
    put_u32(34, (uint32_t)(file_size - sizeof(header)));

    std::string row((size_t)stride, '\0');
    FILE *file = fopen(image_path.c_str(), "wb");
    if (!file) {
        perror(image_path.c_str());
        return false;
    }

    bool written = fwrite(header, 1, sizeof(header), file) == sizeof(header);
    for (int y = 0; written && y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const float concentration = v[(size_t)y * n + x];
            const float level = !(concentration > 0.0f) ? 0.0f :
                                concentration >= 1.0f ? 1.0f : concentration;
            const unsigned char gray = (unsigned char)(255.0f * level + 0.5f);
            memset(&row[3 * (size_t)x], gray, 3);
        }
        written = fwrite(row.data(), 1, row.size(), file) == row.size();
    }
    const bool closed = fclose(file) == 0;
    if (!written || !closed)
        fprintf(stderr, "Falha ao gravar %s\n", image_path.c_str());
    return written && closed;
}

static __device__ int adjacent(int coord, int delta, int n)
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
static __device__ void update_cell(const float *u, const float *v, float *next_u,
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

static double wall_time()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

__global__ void gray_scott_step(const float *current, float *next, int n, size_t count)
{
    const unsigned x = blockIdx.x * blockDim.x + threadIdx.x;
    const unsigned y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x < (unsigned)n && y < (unsigned)n)
        update_cell(current, current + count, next, next + count, n, x, y);
}

static bool cuda_ok(cudaError_t status, const char *operation)
{
    if (status == cudaSuccess)
        return true;
    fprintf(stderr, "%s: %s\n", operation, cudaGetErrorString(status));
    return false;
}

#define CUDA_OK(call) cuda_ok((call), #call)

static bool simulate(float *host, float *current, float *next, int n, int steps,
                     dim3 grid, dim3 block, size_t count, const char *path,
                     const char *gpu, bool optimized)
{
    init_fields(host, host + count, n);
    const size_t bytes = 2 * count * sizeof(float);

    const double start = wall_time();
    if (!CUDA_OK(cudaMemcpy(current, host, bytes, cudaMemcpyHostToDevice)) ||
        !CUDA_OK(cudaDeviceSynchronize()))
        return false;
    const double after_h2d = wall_time();

    for (int step = 0; step < steps; ++step) {
        gray_scott_step<<<grid, block>>>(current, next, n, count);
        if (!CUDA_OK(cudaDeviceSynchronize()))
            return false;
        std::swap(current, next);
    }
    const double after_kernel = wall_time();

    if (!CUDA_OK(cudaMemcpy(host, current, bytes, cudaMemcpyDeviceToHost)))
        return false;
    const double finish = wall_time();
    if (!write_fields(path, host, host + count, count) ||
        !write_image(path, host + count, n))
        return false;

    printf("versao,N,passos,bloco,t_kernel,t_h2d,t_d2h,t_total,gpu\n");
    printf("%s,%d,%d,%ux%u,%.9f,%.9f,%.9f,%.9f,\"",
           optimized ? "otimizada" : "base", n, steps, block.x, block.y,
           after_kernel - after_h2d, after_h2d - start, finish - after_kernel,
           finish - start);
    for (const char *ch = gpu; *ch; ++ch) {
        if (*ch == '"')
            putchar('"');
        putchar(*ch);
    }
    puts("\"");
    return true;
}

int main(int argc, char **argv)
{
    const char *version = argc > 1 ? argv[1] : "base";
    const bool optimized = strcmp(version, "otimizada") == 0;
    const int bx = optimized ? 32 : 16;
    const int by = optimized ? 8 : 16;
    const char *path = optimized ? "otimizada.bin" : "base.bin";
    int n = 32;
    int steps = 3;
    size_t count;

    if ((!optimized && strcmp(version, "base") != 0) ||
        (argc != 1 && argc != 2 && argc != 5) ||
        (argc == 5 && (!parse_positive(argv[2], &n) || !parse_positive(argv[3], &steps))) ||
        !field_count(n, &count) || count > SIZE_MAX / sizeof(float) / 2) {
        fprintf(stderr, "Uso: %s [base|otimizada [N passos saida.bin]]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 5)
        path = argv[4];

    cudaDeviceProp gpu;
    if (!CUDA_OK(cudaGetDeviceProperties(&gpu, 0)))
        return EXIT_FAILURE;
    const dim3 grid(1 + (n - 1) / bx, 1 + (n - 1) / by);
    const dim3 block(bx, by);
    if (bx > gpu.maxThreadsDim[0] || by > gpu.maxThreadsDim[1] ||
        bx > gpu.maxThreadsPerBlock / by || grid.x > (unsigned)gpu.maxGridSize[0] ||
        grid.y > (unsigned)gpu.maxGridSize[1]) {
        fprintf(stderr, "Bloco ou grid excede os limites de %s.\n", gpu.name);
        return EXIT_FAILURE;
    }

    const size_t bytes = 2 * count * sizeof(float);
    float *host = NULL;
    float *current = NULL;
    float *next = NULL;
    bool ok = true;
    if (optimized)
        ok = CUDA_OK(cudaMallocHost((void **)&host, bytes));
    else
        host = (float *)malloc(bytes);

    if (ok && !host) {
        fprintf(stderr, "Memória host insuficiente para a grade.\n");
        ok = false;
    }
    if (ok)
        ok = CUDA_OK(cudaMalloc((void **)&current, bytes)) &&
             CUDA_OK(cudaMalloc((void **)&next, bytes));
    if (ok)
        ok = simulate(host, current, next, n, steps, grid, block, count, path, gpu.name, optimized);

    if (next && !CUDA_OK(cudaFree(next)))
        ok = false;
    if (current && !CUDA_OK(cudaFree(current)))
        ok = false;
    if (host && optimized) {
        if (!CUDA_OK(cudaFreeHost(host)))
            ok = false;
    } else {
        free(host);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
