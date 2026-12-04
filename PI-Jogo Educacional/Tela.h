#ifndef TELA_H
#define TELA_H

#include "Starting.h"

#define LARGURA_JOGO 1080    // o jogo continua sendo desenhado neste tamanho
#define ALTURA_JOGO 720

bool telaIniciar(Game* jogo);                       // chamar depois de criar a janela
void telaAlternar(Game* jogo);                      // troca entre janela e tela cheia
bool telaCheia(void);                               // true = tela cheia (ou janela sem borda)
void telaEvento(Game* jogo);                        // chamar logo depois do al_wait_for_event
bool telaHoraDeDesenhar(Game* jogo);                // uma vez por evento: true = desenhar agora
void telaMostrar(Game* jogo);                       // no lugar do al_flip_display
void telaPosicionarMouse(Game* jogo, int x, int y); // no lugar do al_set_mouse_xy
void telaFechar(Game* jogo);

#endif
