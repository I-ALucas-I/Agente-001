#ifndef FASES_H
#define FASES_H

#include "Starting.h"
#include "Objetos.h"

#define QUANTAS_FASES 15
#define TELAS_POR_FASE 3

//O que a fase entrega ao jogador. Vale para as 3 telas juntas
typedef struct {

    const char* nome;
    int robos;              // vidas além do humano
    int cargasEntidades;    // tiros da arma de entidades (botão esquerdo)
    int cargasBlocos;       // tiros da arma de blocos (botão direito)

} InfoFase;

const InfoFase* faseInfo(int fase);

//Máximo de blocos em um programa nesta tela (0 = sem limite)
int faseLimiteBlocos(int fase, int tela);

//true = nesta tela cada arma só tem um programa: o primeiro tiro trava a edição
bool faseTravaPrograma(int fase, int tela);

//Telas com um robô de serviço já abandonado: só obedece a programas.
//Devolve true e a posição (em pixels) onde ele começa
bool faseRoboPreso(int fase, int tela, int* x, int* y);                 // fase de 1 a 15
bool faseRoboEmUso(int fase, int tela, int* x, int* y);                 // robô em uso sem plataforma de nascimento
const char* faseDica(int fase, int tela, int linha);    // tela de 1 a 3, linha 0 ou 1

//Monta uma tela. Os objetos e inimigos ficam nos arrays de quem chama
void faseMontar(Cenario* c, int fase, int tela, Game* jogo, Platform* nascimento, Platform objetos[], Enemie extras[]);

#endif
