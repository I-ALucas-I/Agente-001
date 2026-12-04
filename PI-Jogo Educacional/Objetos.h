#ifndef OBJETOS_H
#define OBJETOS_H

#include "Player.h"
#include "Enemie.h"
#include "Background.h"

#define MAX_PLATAFORMAS 48
#define MAX_INIMIGOS 8
#define MAX_BALAS 12
#define MAX_PONTOS_LASER 8
#define ALCANCE_MIRA (8 * 36)       // sentinela: distância para mirar no jogador (0 = só para os lados)

// Tiro do canhão ou da sentinela (não é o tiro das armas do jogador)
typedef struct {

    bool ativa;
    float x;
    float y;
    float velX;
    float velY;
    Platform* canhao;       // quem atirou (a bala não bate em quem atirou)
    Enemie* sentinela;
    bool replica;           // tiro de código da sentinela replicadora: não mata nem destrói
    Codigo codigo;          // o código que ele leva (começa com Seguir)

} Bala;

// Tudo o que está na tela. As funções recebem só ele,
// em vez de uma lista de plataformas e inimigos
typedef struct Cenario {

    Platform* plataformas[MAX_PLATAFORMAS];
    int quantasPlataformas;

    Enemie* inimigos[MAX_INIMIGOS];
    int quantosInimigos;

    Player* jogador;
    int quantosPlayers;
    int* pa;

    Bala balas[MAX_BALAS];

    // Caminho de cada laser ligado (para desenhar)
    int laserX[MAX_PLATAFORMAS][MAX_PONTOS_LASER];
    int laserY[MAX_PLATAFORMAS][MAX_PONTOS_LASER];
    int laserPontos[MAX_PLATAFORMAS];

} Cenario;

//Montagem
void cenarioIniciar(Cenario* c, Player p[], int quantosPlayers, int* pa);
void cenarioPlataforma(Cenario* c, Platform* pl);
void cenarioInimigo(Cenario* c, Enemie* e);

//Perguntas sobre o cenário
bool retangulosSeTocam(int x1, int y1, int l1, int a1, int x2, int y2, int l2, int a2);
bool cenarioPodeIr(Cenario* c, int x, int y, int largura, int altura, int dx, int dy, Platform* ignorarP, Enemie* ignorarE);
bool caminhoLivre(Cenario* c, int x, int y, int largura, int altura, int dirX, int dirY, Platform* ignorarP, Enemie* ignorarE);
bool cenarioSobreBotao(Cenario* c, int x, int y, int largura, int altura);

//Programa das plataformas e objetos (chamar para todas, no timer)
void platformCodigo(Platform* pl, Cenario* c, ALLEGRO_EVENT event);

//Move um inimigo em bloco como se fosse uma plataforma (leva quem está em cima).

//Carregador
bool cenarioCarregar(Cenario* c, Enemie* e);
bool cenarioSoltar(Cenario* c, Enemie* e);
void cenarioLargar(Enemie* e);

//O que os objetos fazem sozinhos (chamar no timer, depois das colisões)
void objetosAtualizar(Cenario* c, ALLEGRO_EVENT event);
void objetosDraw(Cenario* c);       // lasers e balas

#endif
