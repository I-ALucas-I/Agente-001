#include "Tela.h"
#include <allegro5/allegro.h>
#include <stdio.h>

//O jogo desenha tudo em uma imagem de 1080 x 720 (jogo->tela).
//No fim de cada quadro essa imagem é copiada para a janela, com a MESMA escala
//na largura e na altura. O que sobrar do monitor fica preto, então nada estica.

//Calcula o tamanho e a posição da imagem dentro da janela
static void telaCalcular(Game* jogo, float* escala, float* x, float* y) {

    float larguraJanela = al_get_display_width(jogo->window);
    float alturaJanela = al_get_display_height(jogo->window);

    float escalaX = larguraJanela / LARGURA_JOGO;
    float escalaY = alturaJanela / ALTURA_JOGO;

    *escala = escalaX < escalaY ? escalaX : escalaY;    //a menor: assim cabe inteira

    *x = (int)((larguraJanela - LARGURA_JOGO * *escala) / 2);
    *y = (int)((alturaJanela - ALTURA_JOGO * *escala) / 2);
}

bool telaIniciar(Game* jogo) {

    int flags = al_get_new_bitmap_flags();

    //Essa imagem é redesenhada inteira a cada quadro, então:
    //VIDEO_BITMAP = fica na placa de vídeo (na memória comum o jogo ficaria muito lento)
    //NO_PRESERVE_TEXTURE = o Allegro não precisa gastar tempo guardando uma cópia dela
    //MIN/MAG_LINEAR = filtro para escalas quebradas (apague para o desenho "serrilhado")
    int filtro = ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR;

    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP | ALLEGRO_NO_PRESERVE_TEXTURE | filtro);

    jogo->tela = al_create_bitmap(LARGURA_JOGO, ALTURA_JOGO);

    if (jogo->tela == NULL) {
        printf("Aviso: nao foi possivel criar a imagem do jogo na placa de video.\n");

        al_set_new_bitmap_flags(flags | filtro);
        jogo->tela = al_create_bitmap(LARGURA_JOGO, ALTURA_JOGO);
    }

    al_set_new_bitmap_flags(flags);     //as próximas imagens voltam ao normal

    if (jogo->tela == NULL) return false;

    al_set_target_bitmap(jogo->tela);   //daqui em diante os desenhos vão para ela
    return true;
}

//Desenhar a tela é a parte cara do jogo. O mouse gera centenas de eventos por segundo:
//desenhando a cada um, a fila de eventos enche e os comandos chegam atrasados.
//Por isso só se desenha depois de um evento do timer (30 por segundo), e de preferência
//quando a fila já está vazia
bool telaHoraDeDesenhar(Game* jogo) {

    static int quadrosPendentes = 0;

    if (jogo->event.type == ALLEGRO_EVENT_TIMER) quadrosPendentes++;

    if (quadrosPendentes == 0) return false;

    //Se a fila não esvaziar nunca, desenha mesmo assim no 3o quadro (a imagem não congela)
    if (quadrosPendentes < 3 && al_is_event_queue_empty(jogo->eventQueue) == false) return false;

    quadrosPendentes = 0;
    return true;
}

//Como está a tela agora
#define MODO_JANELA 0
#define MODO_CHEIA 1            //tela cheia do próprio Allegro
#define MODO_SEM_BORDA 2        //plano B: janela sem borda do tamanho do monitor

static int modoTela = MODO_JANELA;
static int janelaX = 0, janelaY = 0;    //posição da janela antes da tela cheia

//Descobre em qual monitor está o meio da janela
static ALLEGRO_MONITOR_INFO telaMonitor(Game* jogo) {

    int x, y;
    al_get_window_position(jogo->window, &x, &y);

    x += al_get_display_width(jogo->window) / 2;
    y += al_get_display_height(jogo->window) / 2;

    ALLEGRO_MONITOR_INFO monitor = { 0, 0, LARGURA_JOGO, ALTURA_JOGO };
    ALLEGRO_MONITOR_INFO teste;

    for (int i = 0; i < al_get_num_video_adapters(); i++) {

        if (al_get_monitor_info(i, &teste) == false) continue;

        if (i == 0) monitor = teste;    //se não achar, usa o primeiro

        if (x >= teste.x1 && x < teste.x2 && y >= teste.y1 && y < teste.y2) return teste;
    }

    return monitor;
}

//F11 (e o início do jogo): alterna entre a janela de 1080 x 720 e a tela cheia
//As mensagens do printf aparecem na janela preta do console
void telaAlternar(Game* jogo) {

    al_set_target_backbuffer(jogo->window);

    if (modoTela == MODO_JANELA) {

        al_get_window_position(jogo->window, &janelaX, &janelaY);

        ALLEGRO_MONITOR_INFO monitor = telaMonitor(jogo);
        int largura = monitor.x2 - monitor.x1;
        int altura = monitor.y2 - monitor.y1;

        printf("F11: monitor de %d x %d\n", largura, altura);

        //1a tentativa: FULLSCREEN_WINDOW usa a resolução atual do monitor, sem trocá-la
        bool aceitou = al_set_display_flag(jogo->window, ALLEGRO_FULLSCREEN_WINDOW, true);

        if (aceitou == true) al_acknowledge_resize(jogo->window);

        //Não basta o Allegro dizer que deu certo: confere se o tamanho mudou mesmo
        if (aceitou == true && al_get_display_width(jogo->window) >= largura &&
            al_get_display_height(jogo->window) >= altura) {

            modoTela = MODO_CHEIA;
        }
        else {
            printf("F11: a tela cheia do Allegro falhou, usando janela sem borda\n");

            if (aceitou == true) al_set_display_flag(jogo->window, ALLEGRO_FULLSCREEN_WINDOW, false);

            al_set_display_flag(jogo->window, ALLEGRO_FRAMELESS, true);

            if (al_resize_display(jogo->window, largura, altura) == false) {
                printf("F11: nao foi possivel redimensionar a janela\n");
            }

            al_set_window_position(jogo->window, monitor.x1, monitor.y1);
            modoTela = MODO_SEM_BORDA;
        }
    }
    else {

        if (modoTela == MODO_CHEIA) al_set_display_flag(jogo->window, ALLEGRO_FULLSCREEN_WINDOW, false);
        if (modoTela == MODO_SEM_BORDA) al_set_display_flag(jogo->window, ALLEGRO_FRAMELESS, false);

        if (al_resize_display(jogo->window, LARGURA_JOGO, ALTURA_JOGO) == false) {
            printf("F11: nao foi possivel voltar para 1080 x 720\n");
        }

        al_set_window_position(jogo->window, janelaX, janelaY);
        modoTela = MODO_JANELA;
    }

    al_acknowledge_resize(jogo->window);

    al_hide_mouse_cursor(jogo->window);     //continua escondido: o jogo desenha o dele

    printf("F11: a tela agora tem %d x %d\n",
        al_get_display_width(jogo->window), al_get_display_height(jogo->window));

    al_set_target_bitmap(jogo->tela);
}

bool telaCheia(void) {
    return modoTela != MODO_JANELA;
}

void telaEvento(Game* jogo) {

    if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_F11) {
        telaAlternar(jogo);
    }

    //A janela é redimensionável: o Allegro precisa ser avisado do novo tamanho
    if (jogo->event.type == ALLEGRO_EVENT_DISPLAY_RESIZE) {
        al_set_target_backbuffer(jogo->window);
        al_acknowledge_resize(jogo->window);
        al_set_target_bitmap(jogo->tela);
    }

    //Converte a posição do mouse na janela para a posição dentro do jogo.
    //O resto do código continua pensando só em 1080 x 720
    if (jogo->event.type == ALLEGRO_EVENT_MOUSE_AXES ||
        jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
        jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {

        float escala, x, y;
        telaCalcular(jogo, &escala, &x, &y);

        if (escala <= 0) return;

        int jogoX = (jogo->event.mouse.x - x) / escala;
        int jogoY = (jogo->event.mouse.y - y) / escala;

        //Mouse em cima da faixa preta conta como a borda do jogo
        if (jogoX < 0) jogoX = 0;
        if (jogoY < 0) jogoY = 0;
        if (jogoX > LARGURA_JOGO - 1) jogoX = LARGURA_JOGO - 1;
        if (jogoY > ALTURA_JOGO - 1) jogoY = ALTURA_JOGO - 1;

        jogo->event.mouse.x = jogoX;
        jogo->event.mouse.y = jogoY;
    }
}

void telaMostrar(Game* jogo) {

    float escala, x, y;
    telaCalcular(jogo, &escala, &x, &y);

    al_set_target_backbuffer(jogo->window);
    al_clear_to_color(al_map_rgb(0, 0, 0));     //faixas pretas

    al_draw_scaled_bitmap(jogo->tela, 0, 0, LARGURA_JOGO, ALTURA_JOGO,
        x, y, LARGURA_JOGO * escala, ALTURA_JOGO * escala, 0);

    al_flip_display();

    al_set_target_bitmap(jogo->tela);
}

//Faz o contrário da conversão do telaEvento
void telaPosicionarMouse(Game* jogo, int x, int y) {

    float escala, inicioX, inicioY;
    telaCalcular(jogo, &escala, &inicioX, &inicioY);

    al_set_mouse_xy(jogo->window, inicioX + x * escala, inicioY + y * escala);
}

void telaFechar(Game* jogo) {
    al_set_target_backbuffer(jogo->window);
    al_destroy_bitmap(jogo->tela);
}
