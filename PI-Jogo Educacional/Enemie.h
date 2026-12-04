#ifndef ENEMIE_H
#define ENEMIE_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include "Codigo.h"

#define BRACO_SENTINELA_Y 34    // altura do pivô do braço da sentinela, a partir do topo do sprite

//Tipos de inimigo (etapa 5). A patrulha é o seu inimigo original
typedef enum {
    INIMIGO_PATRULHA,
    INIMIGO_DRONE,
    INIMIGO_BLINDADO,
    INIMIGO_CARREGADOR,
    INIMIGO_SENTINELA,
    INIMIGO_CAIXA           // não é inimigo: não machuca e não pode ser programada
} TipoInimigo;

struct Player;
struct Platform;

typedef struct Enemie {

    int x;
    int y;
    int largura;
    int altura;
    float velocidade;
    float velY;
    int mudar;
    ALLEGRO_BITMAP* inimigo;
    Execucao exec;      // programa rodando neste inimigo
    Movimento mov;      // movimento pedido pelo programa
    bool parado;        // true = deixou de patrulhar
    bool inofensivo;    // true = desligado: não machuca (olho azul). Só na montagem
    bool noChao;
    int tipo;                   // TipoInimigo
    float passo;                // velocidade da patrulha
    int inicioX;                // para onde volta no segundo tiro em bloco
    int inicioY;
    int tempo;                  // sentinela: conta o intervalo entre os tiros
    float mira;                 // sentinela: ângulo da arma
    int quadro;                 // relógio das animações
    struct Player* cargaPlayer;     // carregador: corpo que está levando
    struct Enemie* cargaInimigo;    // carregador: inimigo ou caixa que está levando
    bool carregado;             // está em cima de um carregador
    bool noTeleporte;
    bool bloqueado;             // true = não aceita programa (borda amarela no F)
    bool vertical;              // drone: patrulha de cima para baixo em vez de um lado para o outro
    int sentidoY;               // drone vertical: 1 descendo, -1 subindo
    struct Platform* origem;    // patrulha de uma fábrica: ao cair num buraco, volta para ela
    bool replicador;            // sentinela que recebeu um código começando com Seguir
    int anguloArma;             // replicadora: 0 direita, 2 baixo, 4 esquerda, 6 cima (como o canhão)
    int disparo;                // replicadora: ticks até atirar o código (0 = não vai atirar)
    Codigo copia;               // replicadora: o código que ela vai atirar (desde o Seguir)

} Enemie;

//Cria um inimigo na grid (mesma conta do platform). O tamanho é um número de quadrados
void enemie(int* larguraTela, int* alturaTela, int tipo, int gridX, int gridY, Enemie* e, ALLEGRO_BITMAP* bitmap);

void enemieMove(Enemie* e, ALLEGRO_EVENT event);
void enemieDraw(Enemie* e);
struct Cenario;
void enemieCodigo(Enemie* e, struct Cenario* c, int alvoX, ALLEGRO_EVENT event);
void enemieDestaque(Enemie* e);
void sentinelaReceber(Enemie* e, Codigo* codigo);      // chegou nela um código começando com Seguir

#endif
