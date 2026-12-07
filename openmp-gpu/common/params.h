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
