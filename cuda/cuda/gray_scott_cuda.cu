#include <cuda_runtime.h>
#include <omp.h>
#include <utility>
#include "../common/host.h"
#include "../common/model.h"

#ifndef GS_OPTIMIZED
#define GS_OPTIMIZED 0
#endif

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
                     const char *gpu)
{
    init_fields(host, host + count, n);
    const size_t bytes = 2 * count * sizeof(float);

    const double start = omp_get_wtime();
    if (!CUDA_OK(cudaMemcpy(current, host, bytes, cudaMemcpyHostToDevice)) ||
        !CUDA_OK(cudaDeviceSynchronize()))
        return false;
    const double after_h2d = omp_get_wtime();

    for (int step = 0; step < steps; ++step) {
        gray_scott_step<<<grid, block>>>(current, next, n, count);
        if (!CUDA_OK(cudaDeviceSynchronize()))
            return false;
        std::swap(current, next);
    }
    const double after_kernel = omp_get_wtime();

    if (!CUDA_OK(cudaMemcpy(host, current, bytes, cudaMemcpyDeviceToHost)))
        return false;
    const double finish = omp_get_wtime();
    if (!write_fields(path, host, host + count, count))
        return false;

    printf("versao,N,passos,bloco,t_kernel,t_h2d,t_d2h,t_total,gpu\n");
    printf("%s,%d,%d,%ux%u,%.9f,%.9f,%.9f,%.9f,\"",
           GS_OPTIMIZED ? "otimizada" : "base", n, steps, block.x, block.y,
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
    int n, steps;
    int bx = GS_OPTIMIZED ? 32 : 16;
    int by = GS_OPTIMIZED ? 8 : 16;
    size_t count;
    if ((argc != 4 && argc != 6) || !parse_positive(argv[1], &n) ||
        !parse_positive(argv[2], &steps) || !field_count(n, &count) ||
        count > SIZE_MAX / sizeof(float) / 2 ||
        (argc == 6 && (!parse_positive(argv[4], &bx) || !parse_positive(argv[5], &by)))) {
        fprintf(stderr, "Uso: %s N passos saida.bin [bloco_x bloco_y]\n", argv[0]);
        return EXIT_FAILURE;
    }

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
    if (GS_OPTIMIZED)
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
        ok = simulate(host, current, next, n, steps, grid, block, count, argv[3], gpu.name);

    if (next && !CUDA_OK(cudaFree(next)))
        ok = false;
    if (current && !CUDA_OK(cudaFree(current)))
        ok = false;
    if (host && GS_OPTIMIZED) {
        if (!CUDA_OK(cudaFreeHost(host)))
            ok = false;
    } else {
        free(host);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
