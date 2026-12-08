#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Referencia sequencial: matrizes contiguas, Euler explicito, sem atualizacao in-place. */
typedef struct {
    size_t n, steps, patch;
    unsigned int seed;
    float du, dv, feed, kill, dt, noise;
    const char *input, *initial, *output, *csv;
} Options;

static void fail(const char *message) {
    fprintf(stderr, "Erro: %s\n", message);
    exit(EXIT_FAILURE);
}

static double seconds(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) fail("clock_gettime");
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

static unsigned long integer(const char *s) {
    char *end;
    errno = 0;
    unsigned long v = strtoul(s, &end, 10);
    if (errno || *s == '-' || !*s || *end) fail("inteiro invalido");
    return v;
}

static float real(const char *s) {
    char *end;
    errno = 0;
    float v = strtof(s, &end);
    if (errno || !*s || *end || !isfinite(v) || v < 0) fail("real invalido");
    return v;
}

static Options options(int argc, char **argv) {
    Options o = {.n = 512, .steps = 500, .patch = SIZE_MAX, .seed = 42,
                 .du = .16f, .dv = .08f, .feed = .035f, .kill = .060f,
                 .dt = 1.f, .noise = .01f};
    for (int i = 1; i < argc; ++i) {
        const char *key = argv[i];
        if (!strcmp(key, "--help")) {
            puts("Uso: gray_scott_seq [--size N] [--steps T] [--seed S]\n"
                 "  [--du D] [--dv D] [--feed F] [--kill K] [--dt DT]\n"
                 "  [--noise A] [--patch-side L] [--input estado.bin]\n"
                 "  [--save-initial inicio.bin] [--output fim.bin] [--csv metricas.csv]\n"
                 "BIN: U e depois V, float32 little-endian, ordem de linhas, sem cabecalho.\n"
                 "RNG padrao: srand(seed)/rand(), chamadas U e V por celula central.");
            exit(EXIT_SUCCESS);
        }
        if (++i == argc) fail("opcao sem valor");
        const char *v = argv[i];
        if (!strcmp(key, "--size")) o.n = integer(v);
        else if (!strcmp(key, "--steps")) o.steps = integer(v);
        else if (!strcmp(key, "--patch-side")) o.patch = integer(v);
        else if (!strcmp(key, "--seed")) {
            unsigned long seed = integer(v);
            if (seed > UINT_MAX) fail("semente fora do intervalo");
            o.seed = (unsigned int)seed;
        }
        else if (!strcmp(key, "--du")) o.du = real(v);
        else if (!strcmp(key, "--dv")) o.dv = real(v);
        else if (!strcmp(key, "--feed")) o.feed = real(v);
        else if (!strcmp(key, "--kill")) o.kill = real(v);
        else if (!strcmp(key, "--dt")) o.dt = real(v);
        else if (!strcmp(key, "--noise")) o.noise = real(v);
        else if (!strcmp(key, "--input")) o.input = v;
        else if (!strcmp(key, "--save-initial")) o.initial = v;
        else if (!strcmp(key, "--output")) o.output = v;
        else if (!strcmp(key, "--csv")) o.csv = v;
        else fail("opcao desconhecida; consulte --help");
    }
    if (!o.n || o.n > 32768 || !o.dt) fail("exige 1 <= N <= 32768 e dt > 0");
    if (o.patch == SIZE_MAX) o.patch = o.n / 10;
    if (o.patch > o.n) fail("quadrado central maior que a grade");
    if (o.dt * fmaxf(o.du, o.dv) > .25f) fail("difusao explicita exige dt*max(Du,Dv) <= 0.25 (dx=1)");
    return o;
}

static void read_fields(const char *path, float *u, float *v, size_t cells) {
    FILE *f = fopen(path, "rb");
    if (!f) fail("nao foi possivel abrir estado inicial");
    if (fread(u, sizeof(float), cells, f) != cells ||
        fread(v, sizeof(float), cells, f) != cells || fgetc(f) != EOF || ferror(f))
        fail("estado inicial truncado, excedente ou ilegivel");
    if (fclose(f)) fail("falha ao fechar estado inicial");
    for (size_t i = 0; i < cells; ++i)
        if (!isfinite(u[i]) || !isfinite(v[i])) fail("estado inicial contem NaN/Inf");
}

static void write_fields(const char *path, const float *u, const float *v, size_t cells) {
    if (!path) return;
    FILE *f = fopen(path, "wb");
    if (!f) fail("nao foi possivel criar arquivo de campos");
    if (fwrite(u, sizeof(float), cells, f) != cells ||
        fwrite(v, sizeof(float), cells, f) != cells) fail("falha ao escrever campos");
    if (fclose(f)) fail("falha ao fechar arquivo de campos");
}

static float random_noise(float amplitude) {
    return amplitude * (2.f * ((float)rand() / (float)RAND_MAX) - 1.f);
}

static void initialize(float *u, float *v, const Options *o) {
    size_t cells = o->n * o->n;
    for (size_t i = 0; i < cells; ++i) { u[i] = 1.f; v[i] = 0.f; }
    srand(o->seed);
    size_t first = (o->n - o->patch) / 2;
    for (size_t y = first; y < first + o->patch; ++y)
        for (size_t x = first; x < first + o->patch; ++x) {
            size_t i = y * o->n + x;
            u[i] = .50f + random_noise(o->noise);
            v[i] = .25f + random_noise(o->noise);
        }
}

static void step(const float *u, const float *v, float *un, float *vn, const Options *o) {
    size_t n = o->n;
    for (size_t y = 0; y < n; ++y) {
        size_t north = (y ? y - 1 : n - 1) * n;
        size_t south = (y + 1 == n ? 0 : y + 1) * n;
        size_t row = y * n;
        for (size_t x = 0; x < n; ++x) {
            size_t i = row + x;
            size_t west = row + (x ? x - 1 : n - 1);
            size_t east = row + (x + 1 == n ? 0 : x + 1);
            float a = u[i], b = v[i];
            float lap_u = u[north + x] + u[south + x] + u[west] + u[east] - 4.f * a;
            float lap_v = v[north + x] + v[south + x] + v[west] + v[east] - 4.f * b;
            float uvv = a * b * b;
            un[i] = a + o->dt * (o->du * lap_u - uvv + o->feed * (1.f - a));
            vn[i] = b + o->dt * (o->dv * lap_v + uvv - (o->feed + o->kill) * b);
        }
    }
}

int main(int argc, char **argv) {
    double start = seconds();
    Options o = options(argc, argv);
    const uint32_t one = 1;
    if (sizeof(float) != 4 || FLT_MANT_DIG != 24 || *(const unsigned char *)&one != 1)
        fail("formato binario exige IEEE754 float32 e host little-endian");
    size_t cells = o.n * o.n;
    if (cells > SIZE_MAX / (4 * sizeof(float))) fail("dimensoes excedem memoria enderecavel");
    float *storage = malloc(4 * cells * sizeof(float));
    if (!storage) fail("memoria insuficiente");
    float *u = storage, *v = storage + cells;
    float *un = storage + 2 * cells, *vn = storage + 3 * cells;
    if (o.input) read_fields(o.input, u, v, cells);
    else initialize(u, v, &o);
    write_fields(o.initial, u, v, cells);
    double begin = seconds();
    for (size_t t = 0; t < o.steps; ++t) {
        step(u, v, un, vn, &o);
        float *tmp = u; u = un; un = tmp;
        tmp = v; v = vn; vn = tmp;
    }
    double compute = seconds() - begin;
    double sum_u = 0, sum_v = 0;
    float min_u = INFINITY, max_u = -INFINITY, min_v = INFINITY, max_v = -INFINITY;
    for (size_t i = 0; i < cells; ++i) {
        if (!isfinite(u[i]) || !isfinite(v[i])) fail("simulacao produziu NaN/Inf");
        sum_u += u[i]; sum_v += v[i];
        min_u = fminf(min_u, u[i]); max_u = fmaxf(max_u, u[i]);
        min_v = fminf(min_v, v[i]); max_v = fmaxf(max_v, v[i]);
    }
    double io_start = seconds();
    write_fields(o.output, u, v, cells);
    double io = seconds() - io_start;
    FILE *csv = o.csv ? fopen(o.csv, "w") : stdout;
    if (!csv) fail("nao foi possivel criar CSV");
    fprintf(csv, "implementation,size,steps,seed,du,dv,feed,kill,dt,noise,patch_side,time_scope,compute_seconds,io_seconds,total_seconds,sum_u,sum_v,min_u,max_u,min_v,max_v\n");
    fprintf(csv, "seq,%zu,%zu,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%zu,host_to_host,%.9g,%.9g,%.9g,%.17g,%.17g,%.9g,%.9g,%.9g,%.9g\n",
            o.n, o.steps, o.seed, (double)o.du, (double)o.dv, (double)o.feed,
            (double)o.kill, (double)o.dt, (double)o.noise, o.patch, compute, io,
            seconds() - start, sum_u, sum_v, (double)min_u, (double)max_u,
            (double)min_v, (double)max_v);
    if (o.csv && fclose(csv)) fail("falha ao fechar CSV");
    free(storage);
    return EXIT_SUCCESS;
}
