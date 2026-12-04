#ifndef FASETESTE_H
#define FASETESTE_H

#include "Starting.h"
#include "Objetos.h"

#define MAX_OBJETOS_FASE 44
#define MAX_EXTRAS_FASE 8

//Ajudantes para montar telas (usados aqui e em Fases.c)
typedef struct {

    Cenario* c;
    Game* jogo;
    Platform* objetos;
    Enemie* extras;
    int quantosObjetos;
    int quantosExtras;
    bool semNascimento;     // true = a tela não tem a plataforma de nascimento dos robôs
    int nascimentoColuna;   // onde fica a plataforma de nascimento (0 = no lugar de sempre, 1 x 17)
    int nascimentoLinha;

} Montagem;

Platform* criar(Montagem* f, int tipo, int gridX, int gridY, int quantosX, int quantosY);
Platform* criarProgramavel(Montagem* f, int tipo, int gridX, int gridY, int quantosX, int quantosY);
Platform* criarFirewall(Montagem* f, int gridX, int gridY, int quantosX, int quantosY, int angulo);
Enemie* criarInimigo(Montagem* f, int tipo, int gridX, int gridY);
void colocarHumano(Montagem* f, int gridX, int gridY);

// Sala de testes da etapa 5 (2o quadrado do menu de fases). 3 telas
void faseTesteMontar(Cenario* c, int subfase, Game* jogo, Platform* nascimento, Platform objetos[], Enemie extras[]);

#endif
