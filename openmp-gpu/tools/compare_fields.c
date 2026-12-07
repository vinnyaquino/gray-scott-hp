/* Validacao solicitada pelo prompt/ata, pp. 1-2. Suporte C, sem offloading.
 * Leitura exata do contrato binario, erro por campo e rejeicao de NaN/Inf. */
#include <math.h>
#include <string.h>
#include "../common/host.h"

int main(int argc, char **argv)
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
