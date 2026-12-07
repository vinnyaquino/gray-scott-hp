#ifndef GRAY_SCOTT_PARAMS_H
#define GRAY_SCOTT_PARAMS_H

/* Ata, p. 1: manter a mesma inicialização e os mesmos passos nas versões. */
#define GS_SEED 42u
#define GS_STEPS 500
#define GS_N_SMALL 512
#define GS_N_MEDIUM 1024
#define GS_N_LARGE 2048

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
#define GS_ABS_TOL 1e-5

#endif
