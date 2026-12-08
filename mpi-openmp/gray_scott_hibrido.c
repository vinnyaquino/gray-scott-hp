/*
 * Gray-Scott híbrido: a grade é dividida em faixas de linhas entre os processos MPI,
 * e as threads OpenMP dividem as linhas de cada faixa.
 *
 * Uso: mpirun -np P ./gray_scott_hibrido nx ny passos [modo] [saida.bin]
 * No modo 0 os halos são trocados antes do cálculo. No modo 1 o interior da faixa
 * é calculado enquanto os halos chegam.
 */
#include <mpi.h>
#include <omp.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gray_scott_comum.h"

/* Calcula as linhas [i0, i1). Precisa ser chamada dentro de uma região paralela.
 * A primeira e a última coluna ficam fora do laço para fechar a borda periódica sem usar módulo. */
static void atualiza_linhas(const float *restrict u, const float *restrict v,
                            float *restrict un, float *restrict vn,
                            int nx, int i0, int i1)
{
    #pragma omp for schedule(static)
    for (int i = i0; i < i1; i++) {
        const size_t c = (size_t)i * nx;
        const float *uc = u + c, *uu = uc - nx, *ud = uc + nx;
        const float *vc = v + c, *vu = vc - nx, *vd = vc + nx;
        float *unc = un + c, *vnc = vn + c;
        const int ult = nx - 1;

        gs_celula(uc[0], vc[0],
                  gs_laplaciano(uc[0], uu[0], ud[0], uc[ult], uc[1]),
                  gs_laplaciano(vc[0], vu[0], vd[0], vc[ult], vc[1]),
                  &unc[0], &vnc[0]);

        for (int j = 1; j < ult; j++)
            gs_celula(uc[j], vc[j],
                      gs_laplaciano(uc[j], uu[j], ud[j], uc[j - 1], uc[j + 1]),
                      gs_laplaciano(vc[j], vu[j], vd[j], vc[j - 1], vc[j + 1]),
                      &unc[j], &vnc[j]);

        gs_celula(uc[ult], vc[ult],
                  gs_laplaciano(uc[ult], uu[ult], ud[ult], uc[ult - 1], uc[0]),
                  gs_laplaciano(vc[ult], vu[ult], vd[ult], vc[ult - 1], vc[0]),
                  &unc[ult], &vnc[ult]);
    }
}

/* Manda a primeira linha da faixa para o vizinho de cima e a última para o de baixo,
 * recebendo deles as linhas de halo. */
static void troca_bloqueante(float *u, float *v, int nx, int nloc,
                             int cima, int baixo, MPI_Comm com)
{
    float *campo[2] = {u, v};
    for (int c = 0; c < 2; c++) {
        float *f = campo[c];
        MPI_Sendrecv(f + (size_t)nx, nx, MPI_FLOAT, cima, 2 * c,
                     f + (size_t)(nloc + 1) * nx, nx, MPI_FLOAT, baixo, 2 * c,
                     com, MPI_STATUS_IGNORE);
        MPI_Sendrecv(f + (size_t)nloc * nx, nx, MPI_FLOAT, baixo, 2 * c + 1,
                     f, nx, MPI_FLOAT, cima, 2 * c + 1,
                     com, MPI_STATUS_IGNORE);
    }
}

/* A mesma troca, sem esperar: o MPI_Waitall fica no laço principal. */
static void inicia_troca(float *u, float *v, int nx, int nloc,
                         int cima, int baixo, MPI_Comm com, MPI_Request req[8])
{
    float *campo[2] = {u, v};
    for (int c = 0; c < 2; c++) {
        float *f = campo[c];
        MPI_Irecv(f + (size_t)(nloc + 1) * nx, nx, MPI_FLOAT, baixo, 2 * c, com, &req[4 * c]);
        MPI_Irecv(f, nx, MPI_FLOAT, cima, 2 * c + 1, com, &req[4 * c + 1]);
        MPI_Isend(f + (size_t)nx, nx, MPI_FLOAT, cima, 2 * c, com, &req[4 * c + 2]);
        MPI_Isend(f + (size_t)nloc * nx, nx, MPI_FLOAT, baixo, 2 * c + 1, com, &req[4 * c + 3]);
    }
}

/* Junta as faixas no processo 0 e grava o campo inteiro. */
static void grava_campo(FILE *arq, const float *f, int nx, int ny, int nloc,
                        int rank, int nprocs, MPI_Comm com)
{
    int *cont = NULL, *desl = NULL;
    float *global = NULL;
    if (rank == 0) {
        cont = malloc(nprocs * sizeof(int));
        desl = malloc(nprocs * sizeof(int));
        global = malloc((size_t)nx * ny * sizeof(float));
        int base = ny / nprocs, resto = ny % nprocs, pos = 0;
        for (int r = 0; r < nprocs; r++) {
            cont[r] = (base + (r < resto)) * nx;
            desl[r] = pos;
            pos += cont[r];
        }
    }
    MPI_Gatherv(f + (size_t)nx, nloc * nx, MPI_FLOAT,
                global, cont, desl, MPI_FLOAT, 0, com);
    if (rank == 0) {
        fwrite(global, sizeof(float), (size_t)nx * ny, arq);
        free(global);
        free(cont);
        free(desl);
    }
}

int main(int argc, char **argv)
{
    int nivel;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &nivel);

    int nprocs;
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);

    if (argc < 4) {
        int r;
        MPI_Comm_rank(MPI_COMM_WORLD, &r);
        if (r == 0)
            fprintf(stderr, "Uso: mpirun -np P %s nx ny passos [modo 0|1] [saida.bin]\n", argv[0]);
        MPI_Finalize();
        return 1;
    }
    const int nx = atoi(argv[1]);
    const int ny = atoi(argv[2]);
    const int passos = atoi(argv[3]);
    const int modo = argc > 4 ? atoi(argv[4]) : 0;
    const char *saida = argc > 5 ? argv[5] : NULL;

    /* Os processos formam um anel: o último é vizinho do primeiro. */
    MPI_Comm cart;
    int dims = nprocs, periodico = 1, rank, cima, baixo;
    MPI_Cart_create(MPI_COMM_WORLD, 1, &dims, &periodico, 0, &cart);
    MPI_Comm_rank(cart, &rank);
    MPI_Cart_shift(cart, 0, 1, &cima, &baixo);

    if (nx < 3 || ny < nprocs || passos < 0 || (modo != 0 && modo != 1)) {
        if (rank == 0)
            fprintf(stderr, "Parametros invalidos: nx >= 3, ny >= numero de processos, modo 0 ou 1\n");
        MPI_Finalize();
        return 1;
    }
    if (rank == 0 && nivel < MPI_THREAD_FUNNELED)
        fprintf(stderr, "Aviso: o MPI nao garante MPI_THREAD_FUNNELED (nivel %d)\n", nivel);

    /* Se ny não for múltiplo de P, os primeiros processos ficam com uma linha a mais. */
    const int base = ny / nprocs, resto = ny % nprocs;
    const int nloc = base + (rank < resto);
    const int inicio = rank * base + (rank < resto ? rank : resto);

    const size_t tam = (size_t)(nloc + 2) * nx;
    float *u = malloc(tam * sizeof(float));
    float *v = malloc(tam * sizeof(float));
    float *un = malloc(tam * sizeof(float));
    float *vn = malloc(tam * sizeof(float));
    if (!u || !v || !un || !vn) {
        fprintf(stderr, "Processo %d: sem memoria para %zu celulas\n", rank, tam);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Cada thread escreve primeiro nas linhas que vai calcular, assim a memória fica no nó NUMA dela. */
    #pragma omp parallel for schedule(static)
    for (int i = 1; i <= nloc; i++) {
        for (int j = 0; j < nx; j++) {
            const size_t k = (size_t)i * nx + j;
            u[k] = un[k] = 1.0f;
            v[k] = vn[k] = 0.0f;
        }
    }
    float *campos[4] = {u, v, un, vn};
    for (int a = 0; a < 4; a++) {
        memset(campos[a], 0, nx * sizeof(float));
        memset(campos[a] + (size_t)(nloc + 1) * nx, 0, nx * sizeof(float));
    }

    /* Todos geram o quadrado central inteiro e guardam só as próprias linhas,
     * então a condição inicial é a mesma para qualquer divisão. */
    int qi0, qi1, qj0, qj1;
    gs_quadrado(ny, &qi0, &qi1);
    gs_quadrado(nx, &qj0, &qj1);
    gs_rand_t g;
    gs_srand(&g, GS_SEMENTE);
    for (int gi = qi0; gi < qi1; gi++) {
        for (int j = qj0; j < qj1; j++) {
            const float u0 = 0.50f + GS_RUIDO * gs_ruido(&g);
            const float v0 = 0.25f + GS_RUIDO * gs_ruido(&g);
            if (gi >= inicio && gi < inicio + nloc) {
                const size_t k = (size_t)(gi - inicio + 1) * nx + j;
                u[k] = un[k] = u0;
                v[k] = vn[k] = v0;
            }
        }
    }

    const int nthreads = omp_get_max_threads();
    double t_comm = 0.0;
    MPI_Request req[8];

    MPI_Barrier(cart);
    const double t0 = MPI_Wtime();

    /* Só a thread principal fala com o MPI (MPI_THREAD_FUNNELED). */
    #pragma omp parallel
    {
        for (int p = 0; p < passos; p++) {
            if (modo == 0) {
                #pragma omp master
                {
                    const double tc = MPI_Wtime();
                    troca_bloqueante(u, v, nx, nloc, cima, baixo, cart);
                    t_comm += MPI_Wtime() - tc;
                }
                #pragma omp barrier
                atualiza_linhas(u, v, un, vn, nx, 1, nloc + 1);
            } else {
                #pragma omp master
                {
                    const double tc = MPI_Wtime();
                    inicia_troca(u, v, nx, nloc, cima, baixo, cart, req);
                    t_comm += MPI_Wtime() - tc;
                }
                /* o interior não precisa dos halos */
                atualiza_linhas(u, v, un, vn, nx, 2, nloc);
                #pragma omp master
                {
                    const double tc = MPI_Wtime();
                    MPI_Waitall(8, req, MPI_STATUSES_IGNORE);
                    t_comm += MPI_Wtime() - tc;
                }
                #pragma omp barrier
                /* com os halos recebidos, faltam a primeira e a última linha */
                atualiza_linhas(u, v, un, vn, nx, 1, 2);
                if (nloc > 1)
                    atualiza_linhas(u, v, un, vn, nx, nloc, nloc + 1);
            }
            #pragma omp single
            {
                float *tmp = u; u = un; un = tmp;
                tmp = v; v = vn; vn = tmp;
            }
        }
    }

    const double t_total = MPI_Wtime() - t0;
    const double t_comp = t_total - t_comm;

    double su = 0.0, sv = 0.0;
    #pragma omp parallel for reduction(+ : su, sv) schedule(static)
    for (int i = 1; i <= nloc; i++)
        for (int j = 0; j < nx; j++) {
            su += u[(size_t)i * nx + j];
            sv += v[(size_t)i * nx + j];
        }
    double soma_loc[2] = {su, sv}, soma[2];

    double t_total_max, t_comp_max, t_comp_min, t_comm_max, t_comm_soma;
    MPI_Reduce(&t_total, &t_total_max, 1, MPI_DOUBLE, MPI_MAX, 0, cart);
    MPI_Reduce(&t_comp, &t_comp_max, 1, MPI_DOUBLE, MPI_MAX, 0, cart);
    MPI_Reduce(&t_comp, &t_comp_min, 1, MPI_DOUBLE, MPI_MIN, 0, cart);
    MPI_Reduce(&t_comm, &t_comm_max, 1, MPI_DOUBLE, MPI_MAX, 0, cart);
    MPI_Reduce(&t_comm, &t_comm_soma, 1, MPI_DOUBLE, MPI_SUM, 0, cart);
    MPI_Reduce(soma_loc, soma, 2, MPI_DOUBLE, MPI_SUM, 0, cart);

    if (rank == 0)
        printf("%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.10e,%.10e\n",
               modo, nx, ny, passos, nprocs, nthreads,
               t_total_max, t_comp_max, t_comp_min, t_comm_max, t_comm_soma / nprocs,
               soma[0], soma[1]);

    /* U e depois V, em float32, linha a linha */
    if (saida) {
        if ((size_t)nx * ny > INT_MAX) {
            if (rank == 0)
                fprintf(stderr, "Grade grande demais para gravar (limite do MPI_Gatherv)\n");
        } else {
            FILE *arq = NULL;
            if (rank == 0) {
                arq = fopen(saida, "wb");
                if (!arq) {
                    fprintf(stderr, "Nao consegui abrir %s\n", saida);
                    MPI_Abort(MPI_COMM_WORLD, 1);
                }
            }
            grava_campo(arq, u, nx, ny, nloc, rank, nprocs, cart);
            grava_campo(arq, v, nx, ny, nloc, rank, nprocs, cart);
            if (rank == 0)
                fclose(arq);
        }
    }

    free(u);
    free(v);
    free(un);
    free(vn);
    MPI_Comm_free(&cart);
    MPI_Finalize();
    return 0;
}
