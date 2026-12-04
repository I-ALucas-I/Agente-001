#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/keyboard.h>
#include <allegro5/mouse.h>
#include <allegro5/allegro_image.h>

#include "Player.h"
#include "Audio.h"
#include "Starting.h"
#include "Menu.h"
#include "Tela.h"
#include "Fonte.h"

//Escreve o motivo em "erro.txt" (na pasta do jogo) para saber por que ele fechou
static int erro(int codigo, const char* motivo) {

    FILE* arquivo = fopen("erro.txt", "w");

    if (arquivo != NULL) {
        fprintf(arquivo, "Agente 001 fechou com o erro %d: %s\n", codigo, motivo);
        fclose(arquivo);
    }
    return codigo;
}

static ALLEGRO_BITMAP* carregar(const char* arquivo) {
    ALLEGRO_BITMAP* imagem = al_load_bitmap(arquivo);

    if (imagem == NULL) erro(-4, arquivo);
    return imagem;
}

int main() {

    if (al_init() == false) return -1;

    //Pelo Visual Studio o jogo roda na pasta do projeto, onde estão as imagens.
    //Aberto pelo executável, roda em outra pasta: aí as imagens e os sons
    //são procurados na pasta onde o .exe está
    if (al_filename_exists("agente_001_blocos.png") == false) {
        ALLEGRO_PATH* pasta = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
        al_change_directory(al_path_cstr(pasta, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(pasta);
    }

    srand((unsigned)time(NULL));

    al_install_keyboard();
    al_init_primitives_addon();
    al_install_mouse();
    al_init_image_addon();
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(8);
    carregarAudio();

    Game jogo;
    Game* ponteiroJogo = &jogo;

    al_set_new_display_flags(ALLEGRO_WINDOWED | ALLEGRO_RESIZABLE);

    jogo.width = 1080;
    jogo.height = 720;

    jogo.window = al_create_display(jogo.width, jogo.height);
    if (jogo.window == NULL) return erro(-31, "não foi possível criar a janela");

    al_set_window_title(jogo.window, "Agente 001");

    jogo.eventQueue = al_create_event_queue();
    jogo.timer = al_create_timer(1.0 / 30.0);

    if (jogo.eventQueue == NULL) return erro(-2, "fila de eventos");
    if (jogo.timer == NULL) return erro(-3, "timer");

    jogo.bitmapMenu = carregar("agente_001_menu.png");
    jogo.bitmapBackground = carregar("agente_001_background.png");
    jogo.bitmapBlocos = carregar("agente_001_blocos.png");
    jogo.bitmapInimigos = carregar("agente_001_inimigos.png");
    jogo.bitmapPlayer = carregar("agente_001_player.png");

    if (jogo.bitmapMenu == NULL || jogo.bitmapBackground == NULL || jogo.bitmapBlocos == NULL ||
        jogo.bitmapInimigos == NULL || jogo.bitmapPlayer == NULL) return -4;

    jogo.bitmapArmaAgente = al_create_sub_bitmap(jogo.bitmapPlayer, 187, 0, 26, 8);
    jogo.bitmapArmaRobo = al_create_sub_bitmap(jogo.bitmapPlayer, 187, 73, 26, 8);

    if (jogo.bitmapArmaAgente == NULL || jogo.bitmapArmaRobo == NULL) return erro(-8, "recorte da arma");

    al_register_event_source(jogo.eventQueue, al_get_display_event_source(jogo.window));
    al_register_event_source(jogo.eventQueue, al_get_timer_event_source(jogo.timer));
    al_register_event_source(jogo.eventQueue, al_get_keyboard_event_source());
    al_register_event_source(jogo.eventQueue, al_get_mouse_event_source());

    Mouse mouse;

    mouse.mouseX = jogo.width / 2;
    mouse.mouseY = jogo.height / 2;
    mouse.mouse.b_left = false;
    mouse.mouse.b_right = false;

    Mouse* m = &mouse;

    al_set_mouse_xy(jogo.window, mouse.mouseX, mouse.mouseY);
    al_hide_mouse_cursor(jogo.window);

    //A partir daqui o jogo desenha na imagem de 1080 x 720 (F11 = tela cheia)
    if (telaIniciar(ponteiroJogo) == false) return erro(-10, "imagem da tela");
    if (fonteIniciar() == false) return erro(-11, "fonte");

    telaAlternar(ponteiroJogo);
    telaPosicionarMouse(ponteiroJogo, mouse.mouseX, mouse.mouseY);

    al_start_timer(jogo.timer);

    menuControl(ponteiroJogo, m);

    fonteFechar();
    telaFechar(ponteiroJogo);

    al_destroy_timer(jogo.timer);
    al_destroy_display(jogo.window);
    al_destroy_event_queue(jogo.eventQueue);
    al_destroy_bitmap(jogo.bitmapArmaAgente);
    al_destroy_bitmap(jogo.bitmapArmaRobo);
    al_destroy_bitmap(jogo.bitmapBlocos);
    al_destroy_bitmap(jogo.bitmapBackground);
    al_destroy_bitmap(jogo.bitmapInimigos);
    al_destroy_bitmap(jogo.bitmapPlayer);
    al_destroy_bitmap(jogo.bitmapMenu);
    liberarAudio();

    return 0;
}
