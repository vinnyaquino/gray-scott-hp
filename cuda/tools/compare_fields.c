#include <math.h>
#include "../common/host.h"

typedef struct {
    double max_abs;
    double max_ref;
} Errors;

static int compare_plane(FILE *ref, FILE *candidate, size_t count, Errors *errors)
{
    for (size_t i = 0; i < count; ++i) {
        float a, b;
        if (fread(&a, sizeof(a), 1, ref) != 1 ||
            fread(&b, sizeof(b), 1, candidate) != 1 || !isfinite(a) || !isfinite(b))
            return 0;
        const double diff = fabs((double)b - a);
        if (diff > errors->max_abs)
            errors->max_abs = diff;
        if (fabs(a) > errors->max_ref)
            errors->max_ref = fabs(a);
    }
    return 1;
}

static double relative_error(const Errors *errors)
{
    if (errors->max_ref > 0.0)
        return errors->max_abs / errors->max_ref;
    return errors->max_abs == 0.0 ? 0.0 : INFINITY;
}

int main(int argc, char **argv)
{
    int n;
    size_t count;
    double tolerance = GS_ABS_TOL;
    if ((argc != 4 && argc != 5) || !parse_positive(argv[1], &n) ||
        !field_count(n, &count)) {
        fprintf(stderr, "Uso: %s N referencia.bin candidato.bin [tolerancia_abs]\n", argv[0]);
        return 2;
    }
    if (argc == 5) {
        char *end;
        errno = 0;
        tolerance = strtod(argv[4], &end);
        if (errno || end == argv[4] || *end || !isfinite(tolerance) || tolerance < 0) {
            fprintf(stderr, "Tolerância inválida.\n");
            return 2;
        }
    }

    FILE *ref = fopen(argv[2], "rb");
    FILE *candidate = fopen(argv[3], "rb");
    if (!ref || !candidate) {
        fprintf(stderr, "Não foi possível abrir %s ou %s.\n", argv[2], argv[3]);
        if (ref)
            fclose(ref);
        if (candidate)
            fclose(candidate);
        return 2;
    }

    Errors u = {0}, v = {0};
    const int valid = compare_plane(ref, candidate, count, &u) &&
                      compare_plane(ref, candidate, count, &v) &&
                      fgetc(ref) == EOF && fgetc(candidate) == EOF &&
                      !ferror(ref) && !ferror(candidate);
    fclose(ref);
    fclose(candidate);
    if (!valid) {
        fprintf(stderr, "Campos truncados, tamanho inesperado, valores não finitos ou erro de leitura.\n");
        return 2;
    }

    puts("campo,erro_max_abs,erro_rel_inf");
    printf("U,%.9g,%.9g\n", u.max_abs, relative_error(&u));
    printf("V,%.9g,%.9g\n", v.max_abs, relative_error(&v));
    return u.max_abs > tolerance || v.max_abs > tolerance;
}
