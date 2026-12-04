#ifndef STAGES_H
#define STAGES_H

#include "Starting.h"

typedef enum {
    FASE_CONCLUIDA,
    FASE_PERDIDA,
    FASE_PAUSADA,
    FASE_ABANDONADA,
    FASE_CONCLUIDA_MENU     // venceu e escolheu voltar ao menu (a próxima fase é liberada mesmo assim)
} ResultadoFase;

#define FASE_SALA_TESTES 0

//Joga uma fase (1 a 15, ou a sala de testes) e diz como ela terminou
ResultadoFase stage(Game* jogo, Mouse* m, int fase);

#endif
