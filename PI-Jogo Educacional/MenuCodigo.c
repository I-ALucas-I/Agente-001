#include "MenuCodigo.h"
#include "Guia.h"
#include "Fonte.h"
#include <stdio.h>

// Posições do menu. O desenho e o clique usam os mesmos números:
//
//   abas das armas        x = 24 e 176, y = 16 (140 x 52)
//   comandos              4 colunas a partir de x = 24, y = 96 (56 x 56, de 66 em 66)
//   se, senão, por, enq.  x = 24 + i * 66, y = 360
//   barra de início       x = 320, y = 90 (410 x 22)
//   linhas do programa    x = 320, y = 116 + i * 30
//   apagar, limpar        x = 320 e 386, y = 662
//   fechar                x = 674, y = 662
//   direções              x = 770 + d * 66, y = 96
//   valor: menos e mais   x = 770 e 990, y = 176
//   sensores              4 colunas a partir de x = 770, y = 240
//   não                   x = 770, y = 512

void menuCodigoIniciar(MenuCodigo* mc, int nivel) {
    for (int a = 0; a < 2; a++) {
        codigoLimpar(&mc->armas[a]);
        mc->selecionado[a] = -1;
    }
    mc->armaAtual = ARMA_ENTIDADES;
    mc->nivel = nivel;
    mc->aberto = false;
    mc->aba = ABA_PROGRAMAR;
    mc->pagina = 0;
    mc->paginaBlocos = 0;
    mc->robos = 0;
    mc->limite = 0;
    mc->travar = false;
    mc->travada[0] = false;
    mc->travada[1] = false;
}

//Muda o que está liberado (tecla L). Ao bloquear de novo, um programa que usa
//blocos que sumiram é apagado
void menuCodigoNivel(MenuCodigo* mc, int nivel) {
    mc->nivel = nivel;

    for (int a = 0; a < 2; a++) {
        if (codigoPermitido(&mc->armas[a], nivel) == false) {
            codigoLimpar(&mc->armas[a]);
            mc->selecionado[a] = -1;
        }
    }
}

static bool mouseEm(Mouse* m, int x, int y, int largura, int altura) {
    return m->mouseX >= x && m->mouseX < x + largura && m->mouseY >= y && m->mouseY < y + altura;
}

//Qual comando ocupa a posição i da paleta de uma arma (-1 = nenhum)
static int comandoDaPaleta(int arma, int i) {
    for (int c = 0; c < COMANDO_TOTAL; c++) {
        if (comandoDaArma((Comando)c, arma)) {
            if (i == 0) return c;
            i--;
        }
    }
    return -1;
}

static TipoBloco controle(int i) {
    if (i == 0) return BLOCO_SE;
    if (i == 1) return BLOCO_SENAO;
    if (i == 2) return BLOCO_POR;
    return BLOCO_ENQUANTO;
}

static bool usaDirecao(Bloco* b) {
    return b->tipo == BLOCO_COMANDO && (b->comando == COMANDO_MOVER || b->comando == COMANDO_ANDAR || b->comando == COMANDO_PULAR);
}

static bool direcaoValida(Bloco* b, Direcao direcao) {
    if (b->comando == COMANDO_MOVER) return direcao != DIRECAO_ESQUERDA;  //frente, cima e baixo
    if (b->comando == COMANDO_ANDAR) return true;  //cima e baixo no Andar: só o drone
    return direcao != DIRECAO_BAIXO;    //Pular
}

//Valor = quadrados (mover, andar), segundos (esperar) ou voltas (por)
static bool usaValor(Bloco* b) {
    if (b->tipo == BLOCO_POR) return true;
    return b->tipo == BLOCO_COMANDO && (b->comando == COMANDO_MOVER || b->comando == COMANDO_ANDAR ||
        b->comando == COMANDO_ESPERAR || b->comando == COMANDO_GIRAR);
}

static bool usaSensor(Bloco* b) {
    return b->tipo == BLOCO_SE || b->tipo == BLOCO_ENQUANTO;
}

static void apagarSelecionado(MenuCodigo* mc) {
    Codigo* c = &mc->armas[mc->armaAtual];
    int* sel = &mc->selecionado[mc->armaAtual];

    if (*sel < 0 || *sel >= c->quantos) return;

    codigoRemover(c, *sel);

    if (*sel >= c->quantos) *sel = c->quantos - 1;
    else *sel = *sel - 1;
}

void menuCodigoControl(MenuCodigo* mc, Mouse* m, ALLEGRO_EVENT event) {

    if (event.type == ALLEGRO_EVENT_MOUSE_AXES) {
        m->mouseX = event.mouse.x;
        m->mouseY = event.mouse.y;
    }

    if (event.type == ALLEGRO_EVENT_KEY_DOWN) {
        if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) mc->aberto = false;
        if (event.keyboard.keycode == ALLEGRO_KEY_DELETE && mc->travada[mc->armaAtual] == false) apagarSelecionado(mc);
    }

    //Abas de ajuda
    if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT) {
        for (int i = 0; i < ABA_TOTAL; i++) {
            if (mouseEm(m, ABA_X + i * ABA_PASSO, 16, ABA_LARGURA, 52)) { mc->aba = i; return; }
        }
    }

    if (mc->aba != ABA_PROGRAMAR) {
        //clicar em uma arma volta para a programação
        if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT) {
            if (mouseEm(m, 24, 16, 140, 52)) { mc->armaAtual = ARMA_ENTIDADES; mc->aba = ABA_PROGRAMAR; return; }
            if (mouseEm(m, 176, 16, 140, 52)) { mc->armaAtual = ARMA_BLOCOS; mc->aba = ABA_PROGRAMAR; return; }
        }
        guiaControl(mc, m, event);
        return;
    }

    if (event.type != ALLEGRO_EVENT_MOUSE_BUTTON_DOWN || event.mouse.button != ALLEGRO_MOUSE_BUTTON_LEFT) return;

    //Abas

    if (mouseEm(m, 24, 16, 140, 52)) { mc->armaAtual = ARMA_ENTIDADES; return; }
    if (mouseEm(m, 176, 16, 140, 52)) { mc->armaAtual = ARMA_BLOCOS; return; }

    if (mouseEm(m, 674, 662, 56, 46)) { mc->aberto = false; return; }

    //Programa travado: dá para olhar, mas não mudar
    if (mc->travada[mc->armaAtual] == true) return;

    Codigo* c = &mc->armas[mc->armaAtual];
    int* sel = &mc->selecionado[mc->armaAtual];

    //Comandos: entram depois da linha selecionada

    for (int i = 0; i < 12; i++) {
        int comando = comandoDaPaleta(mc->armaAtual, i);

        if (comando >= 0 && mouseEm(m, 24 + (i % 4) * 66, 96 + (i / 4) * 66, 56, 56)) {
            if (mc->limite > 0 && codigoTamanho(c) >= mc->limite) return;
            int novo = codigoInserir(c, *sel, BLOCO_COMANDO, (Comando)comando, mc->nivel);
            if (novo >= 0) *sel = novo;
            return;
        }
    }

    //se, senão, por, enquanto

    for (int i = 0; i < 4; i++) {
        if (mouseEm(m, 24 + i * 66, 360, 56, 56)) {
            if (mc->limite > 0 && codigoTamanho(c) >= mc->limite) return;
            int novo = codigoInserir(c, *sel, controle(i), COMANDO_TRANSFORMAR, mc->nivel);
            if (novo >= 0) *sel = novo;     //o próximo bloco entra dentro dele
            return;
        }
    }

    //Programa

    if (mouseEm(m, 320, 90, 410, 22)) { *sel = -1; return; }

    if (mouseEm(m, 320, 116, 410, 30 * MAX_BLOCOS_CODIGO)) {
        int linha = (m->mouseY - 116) / 30;
        if (linha < c->quantos) *sel = linha;
        return;
    }

    //Apagar, limpar e fechar

    if (mouseEm(m, 320, 662, 56, 46)) { apagarSelecionado(mc); return; }
    if (mouseEm(m, 386, 662, 56, 46)) { codigoLimpar(c); *sel = -1; return; }

    //Opções da linha selecionada

    if (*sel < 0 || *sel >= c->quantos) return;

    Bloco* b = &c->blocos[*sel];

    if (usaDirecao(b)) {
        for (int d = 0; d < 4; d++) {
            if (mouseEm(m, 770 + d * 66, 96, 56, 56) && direcaoValida(b, (Direcao)d)) b->direcao = (Direcao)d;
        }
    }

    if (usaValor(b)) {
        if (mouseEm(m, 770, 176, 44, 44) && b->valor > 1) b->valor--;
        if (mouseEm(m, 990, 176, 44, 44) && b->valor < 10) b->valor++;
    }

    if (usaSensor(b)) {
        for (int s = 0; s < SENSOR_TOTAL; s++) {
            if (sensorLiberado((Sensor)s, mc->nivel) && mouseEm(m, 770 + (s % 4) * 66, 240 + (s / 4) * 66, 56, 56)) {
                b->sensor = (Sensor)s;
            }
        }
        if (nivelDosComandos(mc->nivel) >= 13 && mouseEm(m, 770, 512, 56, 56)) b->negado = !b->negado;
    }
}

//--------------------------------------------------
//  Ajuda: qual bloco está sob o mouse (só os liberados)
//--------------------------------------------------

static bool blocoSobMouse(MenuCodigo* mc, Mouse* m, int* categoria, int* id) {

    for (int i = 0; i < 12; i++) {
        int comando = comandoDaPaleta(mc->armaAtual, i);

        if (comando >= 0 && comandoLiberado((Comando)comando, mc->nivel) && mouseEm(m, 24 + (i % 4) * 66, 96 + (i / 4) * 66, 56, 56)) {
            *categoria = AJUDA_COMANDO;
            *id = comando;
            return true;
        }
    }

    for (int i = 0; i < 4; i++) {
        if (tipoLiberado(controle(i), mc->nivel) && mouseEm(m, 24 + i * 66, 360, 56, 56)) {
            *categoria = AJUDA_CONTROLE;
            *id = controle(i);
            return true;
        }
    }

    Codigo* c = &mc->armas[mc->armaAtual];
    int sel = mc->selecionado[mc->armaAtual];

    if (sel >= 0 && sel < c->quantos && usaSensor(&c->blocos[sel])) {
        for (int s = 0; s < SENSOR_TOTAL; s++) {
            if (sensorLiberado((Sensor)s, mc->nivel) && mouseEm(m, 770 + (s % 4) * 66, 240 + (s / 4) * 66, 56, 56)) {
                *categoria = AJUDA_SENSOR;
                *id = s;
                return true;
            }
        }
        if (nivelDosComandos(mc->nivel) >= 13 && mouseEm(m, 770, 512, 56, 56)) {
            *categoria = AJUDA_NAO;
            *id = 0;
            return true;
        }
    }

    //linha do programa: explica o comando que está nela
    if (mouseEm(m, 320, 116, 410, 30 * MAX_BLOCOS_CODIGO)) {
        int linha = (m->mouseY - 116) / 30;

        if (linha < c->quantos) {
            Bloco* b = &c->blocos[linha];

            *categoria = b->tipo == BLOCO_COMANDO ? AJUDA_COMANDO : AJUDA_CONTROLE;
            *id = b->tipo == BLOCO_COMANDO ? (int)b->comando : (int)(b->tipo);
            return true;
        }
    }

    return false;
}

//--------------------------------------------------
//  Desenhos (formas provisórias)
//--------------------------------------------------

static void setaDraw(Direcao direcao, float cx, float cy, float r, ALLEGRO_COLOR cor) {
    int dx = 0;
    int dy = 0;

    if (direcao == DIRECAO_DIREITA) dx = 1;
    if (direcao == DIRECAO_ESQUERDA) dx = -1;
    if (direcao == DIRECAO_CIMA) dy = -1;
    if (direcao == DIRECAO_BAIXO) dy = 1;

    al_draw_line(cx - dx * r, cy - dy * r, cx, cy, cor, r * 0.45f);
    al_draw_filled_triangle(cx + dx * r, cy + dy * r,
        cx - dy * r * 0.75f, cy + dx * r * 0.75f,
        cx + dy * r * 0.75f, cy - dx * r * 0.75f, cor);
}

//"Para a frente" do Mover: dois triângulos, como o avançar de um vídeo
static void frenteDraw(float cx, float cy, float r, ALLEGRO_COLOR cor) {
    al_draw_filled_triangle(cx - r, cy - r * 0.8f, cx, cy, cx - r, cy + r * 0.8f, cor);
    al_draw_filled_triangle(cx, cy - r * 0.8f, cx + r, cy, cx, cy + r * 0.8f, cor);
}

//Desenha o ícone de um bloco em um quadrado de lado t (u = 1/20 do lado)
static void iconeDraw(TipoBloco tipo, Comando comando, Direcao direcao, float x, float y, float t) {
    float u = t / 20.0f;
    float cx = x + t / 2;
    float cy = y + t / 2;

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR preto = al_map_rgb(25, 25, 25);
    ALLEGRO_COLOR azul = al_map_rgb(40, 90, 200);
    ALLEGRO_COLOR verde = al_map_rgb(30, 140, 70);
    ALLEGRO_COLOR roxo = al_map_rgb(120, 60, 170);
    ALLEGRO_COLOR vermelho = al_map_rgb(190, 50, 50);
    ALLEGRO_COLOR cinza = al_map_rgb(100, 100, 110);

    if (tipo == BLOCO_SE || tipo == BLOCO_SENAO) {      //losango no amarelo
        al_draw_filled_rectangle(x, y, x + t, y + t, al_map_rgb(235, 195, 30));
        al_draw_filled_triangle(cx, y + 3 * u, cx, y + 17 * u, x + 17 * u, cy, preto);

        if (tipo == BLOCO_SE) al_draw_filled_triangle(cx, y + 3 * u, cx, y + 17 * u, x + 3 * u, cy, preto);
        else {                                          //senão: metade vazia
            al_draw_line(cx, y + 3 * u, x + 3 * u, cy, preto, 1.5f * u);
            al_draw_line(x + 3 * u, cy, cx, y + 17 * u, preto, 1.5f * u);
        }
        return;
    }
    if (tipo == BLOCO_POR) {            //três tracinhos de contagem no laranja
        al_draw_filled_rectangle(x, y, x + t, y + t, al_map_rgb(225, 115, 25));
        for (int k = 0; k < 3; k++) al_draw_line(x + (6 + k * 4) * u, y + 5 * u, x + (6 + k * 4) * u, y + 15 * u, branco, 2 * u);
        al_draw_line(x + 4 * u, y + 13 * u, x + 16 * u, y + 7 * u, branco, 2 * u);
        return;
    }
    if (tipo == BLOCO_ENQUANTO) {       //seta circular no laranja
        al_draw_filled_rectangle(x, y, x + t, y + t, al_map_rgb(225, 115, 25));
        al_draw_arc(cx, cy, 6.5f * u, 0.3f, 1.7f * ALLEGRO_PI, branco, 2.8f * u);
        al_draw_filled_triangle(cx + 2 * u, y + u, cx + 9 * u, y + 5 * u, cx + 2 * u, y + 9 * u, branco);
        return;
    }
    if (tipo == BLOCO_FIM) {            //colchete de fechamento
        al_draw_filled_rectangle(x, y, x + t, y + t, cinza);
        al_draw_line(x + 5 * u, y + 4 * u, x + 5 * u, y + 15 * u, branco, 2.5f * u);
        al_draw_line(x + 5 * u, y + 15 * u, x + 16 * u, y + 15 * u, branco, 2.5f * u);
        return;
    }

    //Cor de fundo do comando

    ALLEGRO_COLOR fundo = azul;
    if (comando == COMANDO_TRANSFORMAR || comando == COMANDO_CARREGAR || comando == COMANDO_SOLTAR ||
        comando == COMANDO_DESCARREGAR || comando == COMANDO_SEGUIR) fundo = roxo;
    if (comando == COMANDO_PARAR) fundo = vermelho;
    if (comando == COMANDO_ATIVAR || comando == COMANDO_DESATIVAR) fundo = verde;
    if (comando == COMANDO_ESPERAR) fundo = cinza;

    al_draw_filled_rectangle(x, y, x + t, y + t, fundo);

    if (comando == COMANDO_TRANSFORMAR) {       //quadrado branco
        al_draw_filled_rectangle(x + 5 * u, y + 5 * u, x + 15 * u, y + 15 * u, branco);
    }
    if (comando == COMANDO_MOVER) {             //frente, ou seta para cima ou para baixo
        if (direcao == DIRECAO_FRENTE) frenteDraw(cx, cy, 7 * u, branco);
        else setaDraw(direcao, cx, cy, 7 * u, branco);
    }
    if (comando == COMANDO_ANDAR) {             //seta e pernas
        setaDraw(direcao, cx, y + 6 * u, 5 * u, branco);
        al_draw_line(cx, y + 11 * u, x + 6 * u, y + 18 * u, branco, 2 * u);
        al_draw_line(cx, y + 11 * u, x + 14 * u, y + 18 * u, branco, 2 * u);
    }
    if (comando == COMANDO_PULAR) {             //arco com bolinha
        al_draw_arc(cx, y + 15 * u, 7 * u, ALLEGRO_PI, ALLEGRO_PI, branco, 2 * u);
        al_draw_filled_circle(cx, y + 5 * u, 3 * u, branco);
        if (direcao != DIRECAO_CIMA) setaDraw(direcao, cx, y + 15 * u, 4 * u, branco);
    }
    if (comando == COMANDO_PARAR) {             //barra
        al_draw_filled_rectangle(x + 4 * u, y + 8 * u, x + 16 * u, y + 12 * u, branco);
    }
    if (comando == COMANDO_GIRAR) {             //arco com ponta
        al_draw_arc(cx, cy, 6 * u, ALLEGRO_PI, 1.5f * ALLEGRO_PI, branco, 2.2f * u);
        al_draw_filled_triangle(x + u, cy - u, x + 7 * u, cy - u, x + 4 * u, cy + 5 * u, branco);
        al_draw_filled_circle(cx, cy, 2 * u, branco);
    }
    if (comando == COMANDO_ATIVAR) al_draw_filled_circle(cx, cy, 6 * u, branco);
    if (comando == COMANDO_DESATIVAR) al_draw_circle(cx, cy, 6 * u, branco, 2 * u);
    if (comando == COMANDO_INVERTER) {          //duas setas opostas
        setaDraw(DIRECAO_DIREITA, cx, y + 6 * u, 6 * u, branco);
        setaDraw(DIRECAO_ESQUERDA, cx, y + 14 * u, 6 * u, branco);
    }
    if (comando == COMANDO_CARREGAR) {          //seta para cima e caixa
        al_draw_filled_rectangle(x + 6 * u, y + 11 * u, x + 14 * u, y + 18 * u, branco);
        setaDraw(DIRECAO_CIMA, cx, y + 6 * u, 4 * u, branco);
    }
    if (comando == COMANDO_SOLTAR) {            //caixa e seta para baixo
        al_draw_filled_rectangle(x + 6 * u, y + 2 * u, x + 14 * u, y + 9 * u, branco);
        setaDraw(DIRECAO_BAIXO, cx, y + 14 * u, 4 * u, branco);
    }
    if (comando == COMANDO_ESPERAR) {           //ampulheta
        al_draw_filled_triangle(x + 5 * u, y + 3 * u, x + 15 * u, y + 3 * u, cx, cy, branco);
        al_draw_filled_triangle(x + 5 * u, y + 17 * u, x + 15 * u, y + 17 * u, cx, cy, branco);
    }
    if (comando == COMANDO_DESCARREGAR) {       //bateria com menos
        al_draw_rectangle(x + 3 * u, y + 6 * u, x + 15 * u, y + 14 * u, branco, 1.8f * u);
        al_draw_filled_rectangle(x + 15 * u, y + 8 * u, x + 17.5f * u, y + 12 * u, branco);
        al_draw_filled_rectangle(x + 6 * u, y + 9 * u, x + 12 * u, y + 11 * u, branco);
    }
    if (comando == COMANDO_SEGUIR) {            //bolinha atrás de bolinha
        al_draw_filled_circle(x + 14 * u, cy, 4 * u, branco);
        al_draw_circle(x + 6 * u, cy, 3 * u, branco, 1.8f * u);
    }
}

//Ícones dos sensores: fundo verde-água com desenho escuro
static void sensorDraw(Sensor sensor, float x, float y, float t) {
    float u = t / 20.0f;
    float cx = x + t / 2;
    float cy = y + t / 2;

    ALLEGRO_COLOR fundo = al_map_rgb(90, 205, 195);
    ALLEGRO_COLOR p = al_map_rgb(15, 25, 25);

    al_draw_filled_rectangle(x, y, x + t, y + t, fundo);

    if (sensor == SENSOR_PARADO) {              //sinal de igual
        al_draw_filled_rectangle(x + 4 * u, y + 6 * u, x + 16 * u, y + 9 * u, p);
        al_draw_filled_rectangle(x + 4 * u, y + 12 * u, x + 16 * u, y + 15 * u, p);
    }
    if (sensor == SENSOR_LIGADO) {              //raio
        al_draw_filled_triangle(x + 12 * u, y + 2 * u, x + 5 * u, y + 11 * u, x + 11 * u, y + 11 * u, p);
        al_draw_filled_triangle(x + 9 * u, y + 9 * u, x + 15 * u, y + 9 * u, x + 8 * u, y + 18 * u, p);
    }
    if (sensor == SENSOR_INDO_ESQUERDA) setaDraw(DIRECAO_ESQUERDA, cx, cy, 7 * u, p);
    if (sensor == SENSOR_INDO_DIREITA) setaDraw(DIRECAO_DIREITA, cx, cy, 7 * u, p);
    if (sensor == SENSOR_INDO_CIMA) setaDraw(DIRECAO_CIMA, cx, cy, 7 * u, p);
    if (sensor == SENSOR_INDO_BAIXO) setaDraw(DIRECAO_BAIXO, cx, cy, 7 * u, p);
    if (sensor == SENSOR_EH_INIMIGO) {          //triângulo com olhos
        al_draw_filled_triangle(cx, y + 3 * u, x + 3 * u, y + 17 * u, x + 17 * u, y + 17 * u, p);
        al_draw_filled_circle(x + 8 * u, y + 13 * u, 1.5f * u, fundo);
        al_draw_filled_circle(x + 12 * u, y + 13 * u, 1.5f * u, fundo);
    }
    if (sensor == SENSOR_EH_ROBO) {             //cabeça quadrada com antena
        al_draw_filled_rectangle(x + 5 * u, y + 7 * u, x + 15 * u, y + 17 * u, p);
        al_draw_line(cx, y + 7 * u, cx, y + 3 * u, p, 1.5f * u);
        al_draw_filled_circle(cx, y + 3 * u, 1.5f * u, p);
    }
    if (sensor == SENSOR_EH_DRONE) {            //hélices
        al_draw_filled_circle(cx, cy + 2 * u, 4 * u, p);
        al_draw_line(x + 3 * u, y + 5 * u, x + 17 * u, y + 5 * u, p, 2 * u);
        al_draw_line(cx, y + 5 * u, cx, cy, p, 1.5f * u);
    }
    if (sensor == SENSOR_EH_CARREGADOR) {       //garra
        al_draw_line(x + 5 * u, y + 4 * u, x + 5 * u, y + 14 * u, p, 2.5f * u);
        al_draw_line(x + 15 * u, y + 4 * u, x + 15 * u, y + 14 * u, p, 2.5f * u);
        al_draw_line(x + 4 * u, y + 14 * u, x + 16 * u, y + 14 * u, p, 2.5f * u);
    }
    if (sensor == SENSOR_TEM_BATERIA) {
        al_draw_rectangle(x + 4 * u, y + 6 * u, x + 15 * u, y + 14 * u, p, 1.8f * u);
        al_draw_filled_rectangle(x + 15 * u, y + 8 * u, x + 17.5f * u, y + 12 * u, p);
        al_draw_filled_rectangle(x + 6 * u, y + 8 * u, x + 9 * u, y + 12 * u, p);
    }
    if (sensor == SENSOR_SOBRE_BOTAO) {         //botão com seta em cima
        al_draw_filled_rectangle(x + 4 * u, y + 14 * u, x + 16 * u, y + 17 * u, p);
        setaDraw(DIRECAO_BAIXO, cx, y + 8 * u, 5 * u, p);
    }
    if (sensor == SENSOR_CAMINHO_LIVRE) {       //seta entre duas linhas
        al_draw_line(x + 3 * u, y + 4 * u, x + 17 * u, y + 4 * u, p, 1.5f * u);
        al_draw_line(x + 3 * u, y + 16 * u, x + 17 * u, y + 16 * u, p, 1.5f * u);
        setaDraw(DIRECAO_DIREITA, cx, cy, 5 * u, p);
    }
    if (sensor == SENSOR_CARREGANDO) {          //caixa sobre uma barra
        al_draw_filled_rectangle(x + 6 * u, y + 4 * u, x + 14 * u, y + 11 * u, p);
        al_draw_filled_rectangle(x + 3 * u, y + 14 * u, x + 17 * u, y + 17 * u, p);
    }
}

static void marcaDraw(float x, float y, float largura, float altura) {
    al_draw_rectangle(x - 3, y - 3, x + largura + 3, y + altura + 3, al_map_rgb(255, 255, 255), 3);
}

//Cadeado: bloco ainda não liberado nesta fase
static void cadeadoDraw(float x, float y) {
    al_draw_filled_rectangle(x, y, x + 56, y + 56, al_map_rgb(45, 45, 52));
    al_draw_circle(x + 28, y + 24, 9, al_map_rgb(110, 110, 120), 4);
    al_draw_filled_rectangle(x + 15, y + 26, x + 41, y + 45, al_map_rgb(110, 110, 120));
}

//Quadrado vermelho com círculo cortado = "não"
static void naoDraw(float x, float y, float t) {
    al_draw_filled_rectangle(x, y, x + t, y + t, al_map_rgb(190, 30, 30));
    al_draw_circle(x + t / 2, y + t / 2, t * 0.32f, al_map_rgb(255, 255, 255), t * 0.1f);
    al_draw_line(x + t * 0.28f, y + t * 0.72f, x + t * 0.72f, y + t * 0.28f, al_map_rgb(255, 255, 255), t * 0.1f);
}

void menuCodigoIcone(TipoBloco tipo, Comando comando, Direcao direcao, float x, float y, float t) {
    iconeDraw(tipo, comando, direcao, x, y, t);
}

void menuCodigoSensor(Sensor sensor, float x, float y, float t) {
    sensorDraw(sensor, x, y, t);
}

void menuCodigoNao(float x, float y, float t) {
    naoDraw(x, y, t);
}

//O valor é contado em quadradinhos brancos
static void valorDraw(int quantos, float x, float y) {
    for (int i = 0; i < quantos; i++) {
        al_draw_filled_rectangle(x + i * 15, y, x + i * 15 + 11, y + 14, al_map_rgb(255, 255, 255));
    }
}

//Sprites das armas: entidades (1104, 414) e blocos (1081, 414), 22 pixels de altura
void armaIconeDraw(ALLEGRO_BITMAP* bitmapMenu, int arma, float cx, float cy, float escala) {
    int sx = arma == ARMA_ENTIDADES ? 1104 : 1081;
    int largura = arma == ARMA_ENTIDADES ? 24 : 22;

    al_draw_scaled_bitmap(bitmapMenu, sx, 414, largura, 22,
        cx - largura * escala / 2, cy - 22 * escala / 2, largura * escala, 22 * escala, 0);
}

void menuCodigoDraw(MenuCodigo* mc, Mouse* m, ALLEGRO_BITMAP* bitmapMenu, ALLEGRO_BITMAP* inimigos, ALLEGRO_BITMAP* blocos, int cargas[]) {
    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR painel = al_map_rgb(48, 52, 66);
    ALLEGRO_COLOR corArma[2] = { al_map_rgb(0, 200, 230), al_map_rgb(255, 150, 30) };

    Codigo* c = &mc->armas[mc->armaAtual];
    int sel = mc->selecionado[mc->armaAtual];

    al_clear_to_color(al_map_rgb(22, 24, 34));

    //Abas das armas: o sprite de cada arma e quantas cargas ela ainda tem

    for (int a = 0; a < 2; a++) {
        int x = 24 + a * 152;

        al_draw_filled_rectangle(x, 16, x + 140, 68, painel);

        armaIconeDraw(bitmapMenu, a, x + 32, 42, 2);

        //Quantas cargas esta arma ainda tem
        char texto[16];
        snprintf(texto, sizeof(texto), "x%d", cargas[a]);
        textoDraw(texto, x + 70, 31, 2, corArma[a]);

        if (mc->armaAtual == a) marcaDraw(x, 16, 140, 52);
    }

    //Abas: Programar, Comandos (legenda), Inimigos e Blocos

    static const char* const abas[ABA_TOTAL] = { "Programar", "Comandos", "Inimigos", "Blocos" };

    for (int i = 0; i < ABA_TOTAL; i++) {
        int x = ABA_X + i * ABA_PASSO;

        al_draw_filled_rectangle(x, 16, x + ABA_LARGURA, 68, mc->aba == i ? al_map_rgb(80, 90, 125) : painel);
        textoCentro(abas[i], x + ABA_LARGURA / 2, 31, 2, branco);
        if (mc->aba == i) marcaDraw(x, 16, ABA_LARGURA, 52);
    }

    textoCentro("E: fechar", 430, 18, 2, al_map_rgb(170, 175, 195));
    textoCentro(mc->nivel >= NIVEL_TUDO ? "L: bloquear" : "L: liberar", 430, 44, 2, al_map_rgb(255, 215, 80));

    al_draw_line(24, 78, 1056, 78, corArma[mc->armaAtual], 3);

    if (mc->aba != ABA_PROGRAMAR) {
        guiaDraw(mc, bitmapMenu, inimigos, blocos);
        al_draw_bitmap_region(bitmapMenu, 1235, 197, 9, 12, m->mouseX, m->mouseY, 0);
        return;
    }

    //A arma que está sendo programada e quantos robôs ainda sobram
    char robos[32];
    snprintf(robos, sizeof(robos), "Robôs: %d", mc->robos);

    textoDraw(mc->armaAtual == ARMA_ENTIDADES ? "Botão esquerdo:" : "Botão direito:", 24, 440, 2, corArma[mc->armaAtual]);
    textoDraw(mc->armaAtual == ARMA_ENTIDADES ? "inimigos e robôs" : "blocos e objetos", 24, 466, 2, corArma[mc->armaAtual]);
    textoDraw(robos, 24, 500, 2, al_map_rgb(150, 230, 150));

    //Comandos da arma

    for (int i = 0; i < 12; i++) {
        int comando = comandoDaPaleta(mc->armaAtual, i);
        if (comando < 0) break;

        int x = 24 + (i % 4) * 66;
        int y = 96 + (i / 4) * 66;

        if (comandoLiberado((Comando)comando, mc->nivel)) {
            iconeDraw(BLOCO_COMANDO, (Comando)comando, comando == COMANDO_PULAR ? DIRECAO_CIMA : DIRECAO_DIREITA, x, y, 56);
        }
        else cadeadoDraw(x, y);
    }

    al_draw_line(24, 344, 278, 344, al_map_rgb(90, 90, 110), 2);

    for (int i = 0; i < 4; i++) {
        int x = 24 + i * 66;

        if (tipoLiberado(controle(i), mc->nivel)) iconeDraw(controle(i), COMANDO_TRANSFORMAR, DIRECAO_DIREITA, x, 360, 56);
        else cadeadoDraw(x, 360);
    }

    //Programa: lido de cima para baixo. A barra com o triângulo verde é o início

    al_draw_filled_rectangle(320, 90, 730, 112, painel);
    al_draw_filled_triangle(332, 94, 332, 108, 346, 101, al_map_rgb(90, 230, 120));
    if (sel == -1) marcaDraw(320, 90, 410, 22);

    {
        char contagem[32];
        if (mc->limite > 0) snprintf(contagem, sizeof(contagem), "%d/%d blocos", codigoTamanho(c), mc->limite);
        else snprintf(contagem, sizeof(contagem), "%d blocos", codigoTamanho(c));

        bool cheio = mc->limite > 0 && codigoTamanho(c) >= mc->limite;
        textoDraw(contagem, 722 - textoLargura(contagem, 2), 91, 2, cheio ? al_map_rgb(255, 120, 90) : al_map_rgb(200, 205, 220));

        if (mc->travada[mc->armaAtual]) textoDraw("TRAVADO (R recomeça)", 352, 91, 2, al_map_rgb(255, 120, 90));
        else if (mc->travar) textoDraw("1 programa por tela", 352, 91, 2, al_map_rgb(255, 215, 80));
    }

    for (int i = 0; i < MAX_BLOCOS_CODIGO; i++) {
        int y = 116 + i * 30;

        al_draw_filled_rectangle(320, y + 1, 730, y + 29, i < c->quantos ? painel : al_map_rgb(31, 33, 44));

        if (i >= c->quantos) continue;

        Bloco* b = &c->blocos[i];
        int x = 326 + codigoNivel(c, i) * 30;      //recuo de quem está dentro

        iconeDraw(b->tipo, b->comando, b->direcao, x, y + 3, 24);
        x += 32;

        if (usaSensor(b)) {
            if (b->negado) {
                naoDraw(x, y + 3, 24);
                x += 28;
            }
            sensorDraw(b->sensor, x, y + 3, 24);
            x += 28;
        }
        if (usaValor(b)) valorDraw(b->valor, x + 4, y + 8);

        if (i == sel) al_draw_rectangle(320, y + 1, 730, y + 29, branco, 2);
    }

    //X = apagar linha; lixeira = limpar tudo; visto = fechar

    al_draw_filled_rectangle(320, 662, 376, 708, al_map_rgb(190, 50, 50));
    al_draw_line(337, 674, 359, 696, branco, 5);
    al_draw_line(359, 674, 337, 696, branco, 5);

    al_draw_filled_rectangle(386, 662, 442, 708, al_map_rgb(100, 100, 110));
    al_draw_filled_rectangle(404, 678, 424, 700, branco);
    al_draw_filled_rectangle(400, 671, 428, 675, branco);

    al_draw_filled_rectangle(674, 662, 730, 708, al_map_rgb(30, 140, 70));
    al_draw_line(687, 686, 698, 697, branco, 5);
    al_draw_line(696, 697, 717, 673, branco, 5);

    //Opções da linha selecionada

    if (sel >= 0 && sel < c->quantos) {
        Bloco* b = &c->blocos[sel];

        if (usaDirecao(b)) {
            for (int d = 0; d < 4; d++) {
                if (direcaoValida(b, (Direcao)d) == false) continue;

                int x = 770 + d * 66;
                al_draw_filled_rectangle(x, 96, x + 56, 152, al_map_rgb(40, 90, 200));
                if (b->comando == COMANDO_MOVER && d == DIRECAO_FRENTE) frenteDraw(x + 28, 124, 18, branco);
                else setaDraw((Direcao)d, x + 28, 124, 18, branco);
                if (b->direcao == (Direcao)d) marcaDraw(x, 96, 56, 56);
            }
        }

        if (usaValor(b)) {
            al_draw_filled_rectangle(770, 176, 814, 220, al_map_rgb(80, 85, 105));
            al_draw_filled_rectangle(990, 176, 1034, 220, al_map_rgb(80, 85, 105));
            al_draw_filled_rectangle(780, 195, 804, 201, branco);
            al_draw_filled_rectangle(1000, 195, 1024, 201, branco);
            al_draw_filled_rectangle(1009, 186, 1015, 210, branco);
            valorDraw(b->valor, 826, 191);
        }

        if (usaSensor(b)) {
            for (int s = 0; s < SENSOR_TOTAL; s++) {
                int x = 770 + (s % 4) * 66;
                int y = 240 + (s / 4) * 66;

                if (sensorLiberado((Sensor)s, mc->nivel)) {
                    sensorDraw((Sensor)s, x, y, 56);
                }
                else cadeadoDraw(x, y);

                if (b->sensor == (Sensor)s) marcaDraw(x, y, 56, 56);
            }

            if (nivelDosComandos(mc->nivel) >= 13) naoDraw(770, 512, 56);
            else cadeadoDraw(770, 512);

            if (b->negado) marcaDraw(770, 512, 56, 56);
        }
    }

    //Ajuda do bloco que está sob o mouse (canto de baixo, à direita)

    int categoria;
    int id;

    if (blocoSobMouse(mc, m, &categoria, &id)) guiaAjudaDraw(categoria, id, 770, 584, 290);
    else textoCaixa("Passe o mouse em um bloco para ver o que ele faz.", 770, 584, 290, 2, al_map_rgb(130, 135, 155));

    //Cursor do seu menu

    al_draw_bitmap_region(bitmapMenu, 1235, 197, 9, 12, m->mouseX, m->mouseY, 0);
}


//Embaixo do alvo, um quadrado laranja para cada volta que falta em cada "por" rodando
//(contando a volta atual)
//(um "por" dentro de outro ganha uma fileira a mais, embaixo)
void porDraw(Execucao* ex, int x, int y, int largura) {

    if (ex->rodando == false) return;

    int fileira = 0;

    for (int i = 0; i < ex->codigo.quantos; i++) {
        if (ex->codigo.blocos[i].tipo != BLOCO_POR || ex->porRestante[i] <= 0) continue;

        int voltas = ex->porRestante[i];
        int total = voltas * 8 - 2;
        int qx = x + largura / 2 - total / 2;
        int qy = y + 3 + fileira * 8;

        for (int s = 0; s < voltas; s++) {
            al_draw_filled_rectangle(qx + s * 8 - 1, qy - 1, qx + s * 8 + 7, qy + 7, al_map_rgb(40, 25, 10));
            al_draw_filled_rectangle(qx + s * 8, qy, qx + s * 8 + 6, qy + 6, al_map_rgb(255, 150, 30));
        }
        fileira++;
    }
}

//Aviso em cima do alvo: triângulo vermelho = superaqueceu; X cinza = comando impossível
void avisoDraw(Execucao* ex, int x, int y, int largura) {

    if (ex->tempoAviso <= 0) return;

    int cx = x + largura / 2;
    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);

    if (ex->aviso == AVISO_SUPERAQUECEU) {
        al_draw_filled_triangle(cx, y - 28, cx - 13, y - 5, cx + 13, y - 5, al_map_rgb(230, 40, 40));
        al_draw_filled_rectangle(cx - 2, y - 21, cx + 2, y - 13, branco);
        al_draw_filled_rectangle(cx - 2, y - 11, cx + 2, y - 8, branco);
    }
    if (ex->aviso == AVISO_IMPOSSIVEL) {
        al_draw_filled_rectangle(cx - 10, y - 26, cx + 10, y - 6, al_map_rgb(110, 110, 120));
        al_draw_line(cx - 6, y - 22, cx + 6, y - 10, branco, 3);
        al_draw_line(cx + 6, y - 22, cx - 6, y - 10, branco, 3);
    }
}
