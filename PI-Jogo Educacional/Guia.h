#ifndef GUIA_H
#define GUIA_H

#include "MenuCodigo.h"

//Abas de ajuda do menu de programação: legenda dos comandos, guia dos inimigos e guia dos blocos.
//Mostram só o que o jogador já liberou

void guiaControl(MenuCodigo* mc, Mouse* m, ALLEGRO_EVENT event);
void guiaDraw(MenuCodigo* mc, ALLEGRO_BITMAP* bitmapMenu, ALLEGRO_BITMAP* inimigos, ALLEGRO_BITMAP* blocos);

//Caixa de ajuda da aba Programar: nome e resumo do bloco que está sob o mouse
void guiaAjudaDraw(int categoria, int id, float x, float y, int largura);

#define AJUDA_COMANDO 0
#define AJUDA_CONTROLE 1        // id = TipoBloco
#define AJUDA_SENSOR 2
#define AJUDA_NAO 3

#endif
