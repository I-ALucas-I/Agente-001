#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include "Menu.h"
#include "Starting.h"
#include "Player.h"
#include "stages.h"
#include "Tela.h"
#include "Fases.h"
#include "Audio.h"

//Quadrados da sua imagem de fases (a mesma de antes): 5 por linha.
//A 1a linha é a que você já usava (x = 279, 329, 379, 429, 479 e y = 239).
//As linhas 2 e 3 ficam FASES_ESPACO_Y pixels abaixo: ajuste se a sua imagem for diferente
#define FASES_X 270
#define FASES_Y 240
#define FASES_ESPACO_X 50
#define FASES_ESPACO_Y 50
#define FASES_LARGURA 42
#define FASES_ALTURA 27

//Posição do quadrado da fase i (0 a 14) na sua imagem: cada coluna fica 1 pixel mais à direita
//e cada linha 1 pixel mais abaixo do que o espaço de 50; a 2a e a 3a linhas, mais 1 pixel à direita
static void quadradoFase(int i, int* x, int* y) {
    int coluna = i % 5;
    int linha = i / 5;

    *x = FASES_X + coluna * (FASES_ESPACO_X + 1) + (linha > 0 ? 1 : 0);
    *y = FASES_Y + linha * (FASES_ESPACO_Y + 1);
}

//Tela de configurações: sprite de 100 x 141 em (1411, 30) do agente_001_menu.png.
//As posições abaixo são dentro do sprite (a partir do canto dele)
#define CONFIG_X (140 + 71)
#define CONFIG_Y 216
#define CONFIG_TELA_X 15        //botão de tela cheia (46 x 30): (1426, 49) no PNG
#define CONFIG_TELA_Y 19
#define CONFIG_VOLUME_X 26      //botões + e - do volume (7 x 7): (1437, 90) e (1437, 140)
#define CONFIG_MAIS_Y 60
#define CONFIG_MENOS_Y 110
#define CONFIG_LUZ_X 38         //luzes do volume (4 x 4): a de baixo em (1449, 141), as outras sobem de 7 em 7
#define CONFIG_LUZ_Y 111

//Clique com o botão esquerdo dentro do retângulo (com uma folga para os botões pequenos)
static bool cliqueEm(Game* jogo, Mouse* m, int x, int y, int largura, int altura, int folga) {
    return jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT &&
        m->mouseX >= x - folga && m->mouseX <= x + largura + folga && m->mouseY >= y - folga && m->mouseY <= y + altura + folga;
}

#define ARQUIVO_PROGRESSO "progresso.txt"

//Última fase liberada (1 a 15). Fica salva em progresso.txt, na pasta do jogo
static int faseLiberada = 1;

static void carregarProgresso(void) {
    FILE* arquivo = fopen(ARQUIVO_PROGRESSO, "r");

    if (arquivo != NULL) {
        if (fscanf(arquivo, "%d", &faseLiberada) != 1) faseLiberada = 1;
        fclose(arquivo);
    }
    if (faseLiberada < 1) faseLiberada = 1;
    if (faseLiberada > QUANTAS_FASES) faseLiberada = QUANTAS_FASES;
}

static void salvarProgresso(void) {
    FILE* arquivo = fopen(ARQUIVO_PROGRESSO, "w");

    if (arquivo != NULL) {
        fprintf(arquivo, "%d\n", faseLiberada);
        fclose(arquivo);
    }
}

static void liberarAte(int fase) {
    if (fase > QUANTAS_FASES) fase = QUANTAS_FASES;
    if (fase > faseLiberada) {
        faseLiberada = fase;
        salvarProgresso();
    }
}

//Joga a partir da fase escolhida e segue para as próximas. false = fechar o jogo
static bool jogar(Game* jogo, Mouse* m, int fase) {

    while (true) {

        tocarMusica(musicaDaFase(fase));

        ResultadoFase resultado = stage(jogo, m, fase);

        if (jogo->event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) return false;

        if ((resultado == FASE_CONCLUIDA || resultado == FASE_CONCLUIDA_MENU) && fase >= 1) liberarAte(fase + 1);

        if (resultado == FASE_CONCLUIDA && fase >= 1 && fase < QUANTAS_FASES) fase++;
        else if (resultado != FASE_PERDIDA) return true;
    }
}

void menuControl(Game* jogo, Mouse* m) {

    Screen menu = MENU_INICIAL;

    carregarProgresso();

    bool executando = true;

    while (executando) {

        tocarMusica(MUSICA_MENU);       //nos menus (se já estiver tocando, continua)

        al_wait_for_event(jogo->eventQueue, &jogo->event);
        telaEvento(jogo);

        bool desenhar = telaHoraDeDesenhar(jogo);

        if (jogo->event.type == ALLEGRO_EVENT_MOUSE_AXES) {
            m->mouseX = jogo->event.mouse.x;
            m->mouseY = jogo->event.mouse.y;
        }

        if (menu == MENU_INICIAL) {
         
            if (jogo->event.type == ALLEGRO_EVENT_DISPLAY_CLOSE || (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_ESCAPE)) {
                executando = false;
            }

            if (m->mouseX >= 140 && m->mouseX <= 140 + 71 && m->mouseY >= 383 && m->mouseY <= 383 + 12 && (jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT)) menu = MENU_FASES;
            if (m->mouseX >= 140 && m->mouseX <= 140 + 71 && m->mouseY >= 398 && m->mouseY <= 398 + 12 && (jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT)) menu = MENU_CONFIG;
            if (m->mouseX >= 140 && m->mouseX <= 140 + 71 && m->mouseY >= 413 && m->mouseY <= 413 + 12 && (jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT)) menu = MENU_CONTROLS;
        }

        if (menu == MENU_FASES) {

            if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                menu = MENU_INICIAL;
            }

            //Tecla M: libera a próxima fase trancada
            if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_M) liberarAte(faseLiberada + 1);

            //Cada quadrado abre uma fase liberada. Ao vencer, o jogo segue para a próxima
            for (int i = 0; i < faseLiberada; i++) {

                int x, y;
                quadradoFase(i, &x, &y);

                if (m->mouseX >= x && m->mouseX <= x + FASES_LARGURA && m->mouseY >= y && m->mouseY <= y + FASES_ALTURA && (jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT)) {
                    executando = jogar(jogo, m, i + 1);
                    jogo->event.type = 0;       //o clique que abriu a fase não vale mais no menu
                }
            }

            //Tecla T: sala de testes dos objetos (tudo liberado)
            if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_T) {
                executando = jogar(jogo, m, FASE_SALA_TESTES);
                jogo->event.type = 0;
            }

        }

        if (menu == MENU_CONFIG) {
        
            if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                menu = MENU_INICIAL;
            }

            //Tela cheia: a mesma troca do F11 (a imagem do jogo se ajusta à nova proporção)
            if (cliqueEm(jogo, m, CONFIG_X + CONFIG_TELA_X, CONFIG_Y + CONFIG_TELA_Y, 46, 30, 0)) {
                telaAlternar(jogo);
                jogo->event.type = 0;
            }

            //Volume: toca um som para o jogador ouvir o nível novo
            if (cliqueEm(jogo, m, CONFIG_X + CONFIG_VOLUME_X, CONFIG_Y + CONFIG_MAIS_Y, 7, 7, 4)) {
                audioMudarVolume(1);
                tocarSom(somPulo);
            }
            if (cliqueEm(jogo, m, CONFIG_X + CONFIG_VOLUME_X, CONFIG_Y + CONFIG_MENOS_Y, 7, 7, 4)) {
                audioMudarVolume(-1);
                tocarSom(somPulo);
            }

        }

        if (menu == MENU_CONTROLS) {

            if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                menu = MENU_INICIAL;
            }

        }

        //Os cliques acima valem em qualquer evento; o desenho fica todo aqui embaixo

        if (desenhar == true) {

            al_clear_to_color(al_map_rgb(255, 255, 255));

            al_draw_bitmap_region(jogo->bitmapMenu, 0, 0, 1080, 720, 0, 0, 0);

            if (menu == MENU_FASES) {
                al_draw_bitmap_region(jogo->bitmapMenu, 1080, 0, 330, 194, 140 + 71, 201, 0);

                //Cadeado sobre as fases trancadas
                for (int i = faseLiberada; i < QUANTAS_FASES; i++) {
                    int x, y;
                    quadradoFase(i, &x, &y);

                    al_draw_bitmap_region(jogo->bitmapMenu, 1413, 0, 44, 30, x - 1, y - 1, 0);
                }
            }
            if (menu == MENU_CONFIG) {
                al_draw_bitmap_region(jogo->bitmapMenu, 1411, 30, 100, 141, CONFIG_X, CONFIG_Y, 0);

                //Em tela cheia, o botão troca de desenho
                if (telaCheia() == true) {
                    al_draw_bitmap_region(jogo->bitmapMenu, 1505, 0, 46, 30, CONFIG_X + CONFIG_TELA_X, CONFIG_Y + CONFIG_TELA_Y, 0);
                }

                //Uma luz acesa para cada nível de volume, de baixo para cima
                for (int i = 0; i < audioVolume(); i++) {
                    al_draw_bitmap_region(jogo->bitmapMenu, 1512, 31, 4, 4, CONFIG_X + CONFIG_LUZ_X, CONFIG_Y + CONFIG_LUZ_Y - i * 7, 0);
                }
            }
            if (menu == MENU_CONTROLS) al_draw_bitmap_region(jogo->bitmapMenu, 1080, 195, 153, 194, 140 + 71, 231, 0);

            al_draw_bitmap_region(jogo->bitmapMenu, 1235, 197, 9, 12, m->mouseX, m->mouseY, 0);

            telaMostrar(jogo);
        }
        
    }
}