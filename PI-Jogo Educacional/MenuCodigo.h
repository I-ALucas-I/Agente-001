#ifndef MENUCODIGO_H
#define MENUCODIGO_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include "Codigo.h"
#include "Player.h"

//Abas do menu
#define ABA_PROGRAMAR 0
#define ABA_COMANDOS 1
#define ABA_INIMIGOS 2
#define ABA_BLOCOS 3
#define ABA_TOTAL 4

typedef struct {

    Codigo armas[2];
    int armaAtual;
    int selecionado[2];     // linha selecionada em cada arma; -1 = início
    int nivel;              // fase usada para liberar os blocos
    bool aberto;
    int aba;                // aba que está aparecendo
    int pagina;             // página da legenda: ações, controle ou sensores
    int paginaBlocos;       // página da aba Blocos

    //Informações da tela
    int robos;
    int limite;             // máximo de blocos por programa nesta tela (0 = sem limite)
    bool travar;            // nesta tela, o primeiro tiro trava o programa da arma
    bool travada[2];        // programa travado (só R ou Apagar destravam)

} MenuCodigo;

void menuCodigoIniciar(MenuCodigo* mc, int nivel);
void menuCodigoControl(MenuCodigo* mc, Mouse* m, ALLEGRO_EVENT event);
void menuCodigoDraw(MenuCodigo* mc, Mouse* m, ALLEGRO_BITMAP* bitmapMenu, ALLEGRO_BITMAP* inimigos, ALLEGRO_BITMAP* blocos, int cargas[]);

//Sprite da arma (agente_001_menu.png) com o centro em (cx, cy). escala 1 = tamanho do sprite
void armaIconeDraw(ALLEGRO_BITMAP* bitmapMenu, int arma, float cx, float cy, float escala);

//Abas de ajuda: posição na tela (são 4, lado a lado, de x = 544 até 1052)
#define ABA_X 544
#define ABA_PASSO 129
#define ABA_LARGURA 121
void menuCodigoNivel(MenuCodigo* mc, int nivel);    // tecla L

//Os desenhos dos blocos, usados também pela legenda (Guia.c)
void menuCodigoIcone(TipoBloco tipo, Comando comando, Direcao direcao, float x, float y, float t);
void menuCodigoSensor(Sensor sensor, float x, float y, float t);
void menuCodigoNao(float x, float y, float t);
void avisoDraw(Execucao* ex, int x, int y, int largura);
void porDraw(Execucao* ex, int x, int y, int largura);     // y = embaixo do alvo

#endif
