#ifndef FONTE_H
#define FONTE_H

#include <allegro5/allegro.h>

//Fonte de pixels do jogo. Cada letra ocupa 6 x 11 pixels vezes a escala
//(escala 2 = 12 x 22). Aceita os acentos do português.
//Não usa arquivo nem o addon de fontes: a imagem é montada ao abrir o jogo

#define FONTE_LARGURA 6
#define FONTE_ALTURA 11

bool fonteIniciar(void);        // chamar uma vez, depois de criar a janela
void fonteFechar(void);

int textoLargura(const char* texto, int escala);
void textoDraw(const char* texto, float x, float y, int escala, ALLEGRO_COLOR cor);
void textoSombra(const char* texto, float x, float y, int escala, ALLEGRO_COLOR cor);    // com sombra preta
void textoCentro(const char* texto, float meioX, float y, int escala, ALLEGRO_COLOR cor);

//Quebra o texto em linhas que cabem em "largura". Devolve quantas linhas usou
int textoCaixa(const char* texto, float x, float y, int largura, int escala, ALLEGRO_COLOR cor);

#endif
