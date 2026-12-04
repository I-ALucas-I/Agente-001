#ifndef PLAYER_H
#define PLAYER_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include "Codigo.h"

typedef struct {

	bool a_pressed;
	bool d_pressed;
	bool w_pressed;

}KeyboardPressed;

typedef struct Player {
    
    int x;
    int y;
    int largura;
    int altura;
    float velocidade;
    float velY;
    bool standing;
    bool active;
    bool inUse;
    bool used;
    int olhar;
    int anima;
    int quadro;
    int playerAtual;
    KeyboardPressed keyboard;
    ALLEGRO_BITMAP* player;
    ALLEGRO_BITMAP* gun;
    bool virouBloco;    // corpo abandonado transformado em bloco
    Execucao exec;      // programa rodando neste corpo
    Movimento mov;      // movimento do corpo abandonado
    bool carregado;     // está em cima de um carregador
    bool protegido;     // acabou de entrar: ainda não foi levado para o nascimento
    bool noTeleporte;

}Player;

typedef struct {

    bool b_right;
    bool b_left;

}MousePressed;

typedef struct {

    int mouseX;
    int mouseY;
    int gunX;
    int gunY;
    float angle;
    MousePressed mouse;

}Mouse;

typedef struct {

    float leftShotX;        // float: com int a parte quebrada da velocidade se perdia a cada passo
    float leftShotY;
    float leftShotSpdX;
    float leftShotSpdY;
    bool leftActive;
    bool leftUsed;

    float rightShotX;
    float rightShotY;
    float rightShotSpdX;
    float rightShotSpdY;
    bool rightActive;
    bool rightUsed;

}Shot;

void playerMorrer(Player p[], int quantos, int i, int* pa);
void playerMove(Player* p, ALLEGRO_EVENT event);
struct Cenario;
void playerCodigo(Player* p, struct Cenario* c, int alvoX, ALLEGRO_EVENT event);
void playerSoltarTeclas(Player* p);
void playerSystem(Player p[], int quantos, int* pa, ALLEGRO_EVENT event);
void playerDraw(Player p[], int quantos);
void playerDestaque(Player p[], int quantos);
void gun(Mouse* m, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Player* p, ALLEGRO_EVENT event);
void shot(Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, ALLEGRO_EVENT event);
void gunDraw(Mouse* m, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Player* p);
#endif
