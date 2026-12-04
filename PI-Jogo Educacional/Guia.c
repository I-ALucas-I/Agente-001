#include "Guia.h"
#include "Fonte.h"
#include "Background.h"
#include <allegro5/allegro_primitives.h>
#include <stdio.h>

//true = as fichas de blocos e de inimigos mostram tudo o que existe no jogo, em qualquer fase.
//false = cada ficha (e cada linha dela) só aparece a partir da fase em que o bloco surge
#define FICHAS_TODAS true

static int nivelDasFichas(int nivel) {
    return FICHAS_TODAS ? NIVEL_TUDO : nivel;
}

//--------------------------------------------------
//  Textos da legenda (curtos: no máximo 2 linhas de 37 letras)
//--------------------------------------------------

typedef struct {

    const char* nome;
    const char* texto;

} Verbete;

//Mesma ordem do enum Comando
static const Verbete COMANDOS[COMANDO_TOTAL] = {
    { "Transformar", "Inimigo ou robô deixado vira bloco: chão e parede, sem dano." },
    { "Mover",       "Plataforma: anda para a frente (seta), sobe ou desce." },
    { "Parar",       "Para movimento ou patrulha. Para plataforma e desliga esteira." },
    { "Girar",       "Canhão 45 graus; laser e ventilador 90; espelho troca de lado." },
    { "Ativar",      "Liga objeto, abre porta, estica ponte ou dispara o canhão." },
    { "Desativar",   "Desliga objeto, recolhe a ponte ou fecha a porta." },
    { "Andar",       "Anda os quadrados escolhidos. Só o drone sobe e desce." },
    { "Pular",       "Pula para cima ou para um lado. Precisa estar no chão." },
    { "Inverter",    "Volta de onde veio. Patrulha, esteira, plataforma: troca o lado." },
    { "Carregar",    "Carregador pega caixa, patrulha ou robô a 1 quadrado." },
    { "Soltar",      "Carregador solta a carga na frente dele. Precisa de espaço." },
    { "Esperar",     "Espera os segundos escolhidos antes do próximo bloco." },
    { "Descarregar", "Gasta 1 de bateria. Sem bateria, a barreira dele some." },
    { "Seguir",      "O alvo segue você. Inimigo seguindo não causa dano." }
};

//Mesma ordem do enum TipoBloco (o comando comum não aparece aqui)
static const Verbete CONTROLES[] = {
    { "",         "" },
    { "Se",       "Testa um sensor uma vez. Só roda o que está dentro se for sim." },
    { "Senão",    "Fica dentro do Se. Roda quando a resposta for não." },
    { "Por",      "Repete o que está dentro o número de vezes escolhido." },
    { "Enquanto", "Repete enquanto for sim. Esquenta após 40 voltas ou 30 s." },
    { "Fim",      "Criado sozinho: marca onde termina o bloco de controle." }
};

//Mesma ordem do enum Sensor
static const Verbete SENSORES[SENSOR_TOTAL] = {
    { "Parado",           "O alvo está sem se mover?" },
    { "Ligado",           "O objeto está ligado, ou a porta está aberta?" },
    { "Indo à esquerda",  "O alvo está indo para a esquerda?" },
    { "Indo à direita",   "O alvo está indo para a direita?" },
    { "Indo para cima",   "O alvo está subindo?" },
    { "Indo para baixo",  "O alvo está descendo ou caindo?" },
    { "É inimigo",        "O alvo é um inimigo?" },
    { "É robô",           "O alvo é um robô deixado para trás?" },
    { "É drone",          "O alvo é um drone?" },
    { "É carregador",     "O alvo é um carregador?" },
    { "Tem bateria",      "O gerador ainda tem bateria?" },
    { "Sobre botão",      "O alvo está encostado em um botão?" },
    { "Caminho livre",    "Há espaço um quadrado à frente do alvo?" },
    { "Carregando",       "O carregador está levando algo?" }
};

static const Verbete NAO = { "Não", "Inverte a resposta do sensor. Exemplo: não parado." };

//--------------------------------------------------
//  Textos dos inimigos. Cada linha só aparece a partir de um nível,
//  para não falar de blocos que o jogador ainda não tem
//--------------------------------------------------

#define MAX_LINHAS_INIMIGO 5

typedef struct {

    const char* nome;
    int nivel;                  // a partir de qual fase aparece
    int sx, sy, largura, altura;    // desenho na folha dos inimigos (estado perigoso)
    struct { int nivel; const char* texto; } linhas[MAX_LINHAS_INIMIGO];

} Ficha;

static const Ficha FICHAS[] = {
    { "Patrulha", 1, 0, 0, 36, 36, {
        { 1, "Anda e vira nas paredes." },
        { 1, "Encostou, o corpo se perde." },
        { 1, "Transformar: vira um degrau." },
        { 4, "Aceita Andar e Pular." },
        { 7, "Inverter troca o lado dela." } } },
    { "Caixa", 6, 0, 367, 36, 36, {
        { 6, "Não é inimigo nem recebe tiro." },
        { 6, "Aperta botões. Pesa 1." },
        { 6, "A esteira consegue levá-la." },
        { 9, "O carregador a carrega." },
        { 14, "O eletroímã a puxa." } } },
    { "Drone", 1, 0, 37, 72, 36, {
        { 1, "Voa de um lado para o outro." },
        { 1, "Sem gravidade, até em bloco." },
        { 4, "Andar também sobe e desce." },
        { 8, "Sensor: é drone." },
        { 4, "Não consegue pular." } } },
    { "Blindado", 8, 0, 148, 72, 72, {
        { 8, "Grande, lento, 2 x 2. Pesa 3." },
        { 8, "Atravessa o fogo do firewall." },
        { 8, "Aperta botões com o corpo." },
        { 8, "Em bloco: degrau de 2 de altura." },
        { 14, "O eletroímã consegue puxá-lo." } } },
    { "Carregador", 6, 0, 221, 36, 72, {
        { 6, "Olho vermelho machuca; azul, não." },
        { 9, "Pega caixa, patrulha ou robô." },
        { 9, "Nunca carrega o humano." },
        { 9, "Solta para o lado que olha." },
        { 9, "Pesa 2 (3 com carga)." } } },
    { "Sentinela", NIVEL_TUDO, 0, 294, 36, 72, {
        { NIVEL_TUDO, "Não anda. Mira e atira em você." },
        { NIVEL_TUDO, "Atira a cada 2 segundos." },
        { NIVEL_TUDO, "Em bloco, para de atirar." },
        { NIVEL_TUDO, "Seguindo, só mira." },
        { NIVEL_TUDO, "Extra: só na sala de testes." } } }
};

#define QUANTAS_FICHAS ((int)(sizeof(FICHAS) / sizeof(FICHAS[0])))

//--------------------------------------------------
//  Quais verbetes da página atual estão liberados
//--------------------------------------------------

enum { PAGINA_COMANDOS, PAGINA_CONTROLE, PAGINA_SENSORES, PAGINA_TOTAL };

typedef struct {

    int categoria;
    int id;

} Entrada;

static int entradas(int pagina, int nivel, Entrada lista[]) {

    int n = 0;

    if (pagina == PAGINA_COMANDOS) {
        for (int c = 0; c < COMANDO_TOTAL; c++) {
            if (comandoLiberado((Comando)c, nivel)) { lista[n].categoria = AJUDA_COMANDO; lista[n].id = c; n++; }
        }
    }
    if (pagina == PAGINA_CONTROLE) {
        for (int t = BLOCO_SE; t <= BLOCO_ENQUANTO; t++) {
            if (tipoLiberado((TipoBloco)t, nivel)) { lista[n].categoria = AJUDA_CONTROLE; lista[n].id = t; n++; }
        }
        if (n > 0) { lista[n].categoria = AJUDA_CONTROLE; lista[n].id = BLOCO_FIM; n++; }
        if (nivelDosComandos(nivel) >= 13) { lista[n].categoria = AJUDA_NAO; lista[n].id = 0; n++; }
    }
    if (pagina == PAGINA_SENSORES) {
        //sensores só fazem sentido depois que o "se" existe
        for (int s = 0; s < SENSOR_TOTAL && tipoLiberado(BLOCO_SE, nivel); s++) {
            if (sensorLiberado((Sensor)s, nivel)) { lista[n].categoria = AJUDA_SENSOR; lista[n].id = s; n++; }
        }
    }

    return n;
}

static const Verbete* verbete(int categoria, int id) {
    if (categoria == AJUDA_COMANDO) return &COMANDOS[id];
    if (categoria == AJUDA_CONTROLE) return &CONTROLES[id];
    if (categoria == AJUDA_SENSOR) return &SENSORES[id];
    return &NAO;
}

static void iconeVerbete(int categoria, int id, float x, float y, float t) {
    if (categoria == AJUDA_COMANDO) {
        menuCodigoIcone(BLOCO_COMANDO, (Comando)id, id == COMANDO_PULAR ? DIRECAO_CIMA : DIRECAO_DIREITA, x, y, t);
    }
    if (categoria == AJUDA_CONTROLE) menuCodigoIcone((TipoBloco)id, COMANDO_TRANSFORMAR, DIRECAO_DIREITA, x, y, t);
    if (categoria == AJUDA_SENSOR) menuCodigoSensor((Sensor)id, x, y, t);
    if (categoria == AJUDA_NAO) menuCodigoNao(x, y, t);
}

//Imagem do menu (sprites das armas), guardada pelo guiaDraw
static ALLEGRO_BITMAP* folhaMenu = NULL;

//Sprites das armas que aceitam o comando: entidades (botão esquerdo) e blocos (botão direito)
static void marcasDeArma(Comando comando, float x, float y) {
    if (comandoDaArma(comando, ARMA_ENTIDADES)) armaIconeDraw(folhaMenu, ARMA_ENTIDADES, x, y, 1);
    if (comandoDaArma(comando, ARMA_BLOCOS)) armaIconeDraw(folhaMenu, ARMA_BLOCOS, x + 26, y, 1);
}

void guiaAjudaDraw(int categoria, int id, float x, float y, int largura) {

    const Verbete* v = verbete(categoria, id);

    textoDraw(v->nome, x, y, 2, al_map_rgb(255, 215, 80));
    textoCaixa(v->texto, x, y + 26, largura, 2, al_map_rgb(215, 218, 230));
}

//--------------------------------------------------
//  Cliques e desenho
//--------------------------------------------------

//--------------------------------------------------
//  Guia dos blocos (aba Blocos): como o dos inimigos, cada linha
//  só aparece a partir de uma fase. 6 fichas por página
//--------------------------------------------------

#define FICHAS_POR_PAGINA 6
#define SEM_DESENHO -1          //área de interferência: desenhada com faixas

static const Ficha BLOCOS[] = {
    { "Mola", 12, 0, 684, 36, 36, {
        { 12, "Pisou em cima, sobe bem alto." },
        { 12, "Fica apoiada em um chão." },
        { 12, "Vai junto com a plataforma." },
        { 12, "Também lança inimigos." } } },
    { "Madeira", 1, 0, 36, 36, 36, {
        { 1, "Só segura por cima." },
        { 1, "Por baixo e pelos lados, passa." },
        { 1, "Os tiros atravessam." } } },
    { "Placa de fim", 1, 220, 108, 36, 36, {
        { 1, "Marca a saída da fase." } } },
    { "Plataforma móvel", 2, 149, 72, 107, 36, {
        { 2, "Mover: frente (seta), sobe," },
        { 2, "desce. Leva o que está em cima." },
        { 7, "Algumas vão e voltam sozinhas." },
        { 7, "Inverter troca o lado da seta." } } },
    { "Teleporte", 14, 180, 0, 36, 72, {
        { 14, "Entrou em um, sai no outro." },
        { 14, "Passa para o outro lado." } } },
    { "Lança-chamas", 4, 0, 164, 36, ESPESSURA_LANCA, {
        { 4, "O fogo mata quem encostar." },
        { 4, "Apaga com os botões dele" },
        { 4, "apertados por 1,5 segundo." },
        { 4, "O tiro atravessa o fogo." },
        { 8, "O blindado passa pelo fogo." } } },
    { "Barreira", 3, 3, 180, 30, 36, {
        { 3, "Fecha a passagem." },
        { 3, "O tiro do canhão a destrói." },
        { 13, "Gerador vazio também destrói." } } },
    { "Canhão", 3, 39, 255, 33, 30, {
        { 3, "Girar: 45 graus por vez." },
        { 3, "Ativar: atira e quebra barreiras." } } },
    { "Ventilador", 8, 0, 288, 72, 18, {
        { 8, "Ativar liga; Desativar desliga." },
        { 8, "Ligado, sopra você para cima." },
        { 8, "Girar muda para onde sopra." } } },
    { "Laser", 6, 36, 324, 36, 36, {
        { 6, "Ligado, o raio mata quem passa." },
        { 6, "Desativar desliga o laser." },
        { 6, "Girar muda a direção do raio." } } },
    { "Espelho", 6, 0, 360, 36, 36, {
        { 6, "Desvia o raio do laser." },
        { 6, "Girar troca o lado do espelho." } } },
    { "Receptor", 7, 220, 165, 36, 15, {
        { 7, "Liga com o laser vindo de cima" },
        { 7, "e abre o que estiver ligado." },
        { 7, "Dá para ficar em pé nele." } } },
    { "Botão", 4, 0, 129, 36, 15, {
        { 4, "Apertado por você e por robôs." },
        { 4, "Inimigos também apertam." },
        { 6, "Caixas e plataformas também." },
        { 4, "Abre o que estiver ligado." } } },
    { "Ponte", 9, 0, 216, 108, 18, {
        { 9, "Ativar estica a ponte." },
        { 9, "Desativar recolhe a ponte." } } },
    { "Esteira", 7, 0, 396, 108, 36, {
        { 7, "Leva o que estiver em cima." },
        { 7, "Desativar para; Ativar liga." },
        { 7, "Inverter troca o lado." } } },
    { "Piso frágil", 7, 0, 468, 72, 36, {
        { 7, "Com peso 3 ou mais em cima," },
        { 7, "racha e quebra em 1 segundo." },
        { 7, "Pular não conserta a rachadura." } } },
    { "Porta temporizada", 11, 0, 504, 54, 108, {
        { 11, "Ativar abre por 3 segundos." },
        { 11, "Desativar fecha a porta." },
        { 11, "Não fecha em cima de ninguém." } } },
    { "Gerador", 13, 36, 612, 36, 36, {
        { 13, "Até 5 de bateria (as luzes)." },
        { 13, "Descarregar gasta 1 de carga." },
        { 13, "Vazio, destrói a barreira" },
        { 13, "ou desliga o laser ligado." } } },
    { "Ímã", 14, 72, 648, 72, 36, {
        { 14, "Ativar liga; Desativar solta." },
        { 14, "Puxa quem está embaixo dele:" },
        { 14, "caixa, blindado e robôs." } } },
    { "Área de interferência", 15, SEM_DESENHO, 0, 72, 72, {
        { 15, "Os tiros que entram se perdem." },
        { 15, "Você passa normalmente." } } },
    { "Espinhos", 3, 220, 201, 36, 15, {
        { 3, "Encostar mata você e os robôs." },
        { 3, "Os inimigos não se machucam." } } },
    { "Fábrica de inimigos", NIVEL_TUDO, 184, 216, 72, 72, {
        { NIVEL_TUDO, "Solta patrulhas pela boca." },
        { NIVEL_TUDO, "Cada uma gasta 1 de carga." },
        { NIVEL_TUDO, "Desativar para a fábrica." },
        { NIVEL_TUDO, "Descarregar gasta a bateria." } } }
};

#define QUANTOS_BLOCOS ((int)(sizeof(BLOCOS) / sizeof(BLOCOS[0])))

//Quantas fichas de blocos o jogador já pode ver
static int blocosLiberados(int nivel) {
    int n = 0;
    for (int i = 0; i < QUANTOS_BLOCOS; i++) {
        if (nivel >= BLOCOS[i].nivel) n++;
    }
    return n;
}

static int paginasBlocos(int nivel) {
    return (blocosLiberados(nivel) + FICHAS_POR_PAGINA - 1) / FICHAS_POR_PAGINA;
}

//Botões das páginas dos blocos: x = 24 + i * 70, y = 88 (60 x 34)
static void blocosControl(MenuCodigo* mc, Mouse* m) {
    for (int p = 0; p < paginasBlocos(nivelDasFichas(mc->nivel)); p++) {
        if (m->mouseX >= 24 + p * 70 && m->mouseX < 84 + p * 70 && m->mouseY >= 88 && m->mouseY < 122) mc->paginaBlocos = p;
    }
}

//Botões das páginas da legenda: x = 24 + i * 190, y = 88 (180 x 34)
void guiaControl(MenuCodigo* mc, Mouse* m, ALLEGRO_EVENT event) {

    if (event.type != ALLEGRO_EVENT_MOUSE_BUTTON_DOWN || event.mouse.button != ALLEGRO_MOUSE_BUTTON_LEFT) return;

    if (mc->aba == ABA_BLOCOS) blocosControl(mc, m);
    if (mc->aba != ABA_COMANDOS) return;

    Entrada lista[COMANDO_TOTAL + SENSOR_TOTAL];

    for (int p = 0; p < PAGINA_TOTAL; p++) {
        if (entradas(p, mc->nivel, lista) > 0 &&
            m->mouseX >= 24 + p * 190 && m->mouseX < 204 + p * 190 && m->mouseY >= 88 && m->mouseY < 122) mc->pagina = p;
    }
}

static void legendaDraw(MenuCodigo* mc) {

    static const char* const paginas[PAGINA_TOTAL] = { "Ações", "Controle", "Sensores" };

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR painel = al_map_rgb(48, 52, 66);
    ALLEGRO_COLOR cinza = al_map_rgb(170, 175, 195);

    Entrada lista[COMANDO_TOTAL + SENSOR_TOTAL];

    if (entradas(mc->pagina, mc->nivel, lista) == 0) mc->pagina = PAGINA_COMANDOS;

    //Só aparecem as páginas que já têm alguma coisa
    for (int p = 0; p < PAGINA_TOTAL; p++) {
        if (entradas(p, mc->nivel, lista) == 0) continue;

        int x = 24 + p * 190;
        al_draw_filled_rectangle(x, 88, x + 180, 122, p == mc->pagina ? al_map_rgb(80, 90, 125) : painel);
        textoCentro(paginas[p], x + 90, 94, 2, branco);
    }

    if (mc->pagina == PAGINA_COMANDOS) {
        armaIconeDraw(folhaMenu, ARMA_ENTIDADES, 630, 105, 1);
        textoDraw("botão esquerdo", 648, 94, 2, cinza);
        armaIconeDraw(folhaMenu, ARMA_BLOCOS, 844, 105, 1);
        textoDraw("botão direito", 860, 94, 2, cinza);
    }

    int quantos = entradas(mc->pagina, mc->nivel, lista);
    int porColuna = (quantos + 1) / 2;
    if (porColuna < 4) porColuna = quantos;     //poucos verbetes: uma coluna só

    for (int i = 0; i < quantos; i++) {
        int x = 24 + (i / porColuna) * 522;
        int y = 132 + (i % porColuna) * 80;

        al_draw_filled_rectangle(x, y, x + 510, y + 76, painel);
        iconeVerbete(lista[i].categoria, lista[i].id, x + 8, y + 14, 48);

        const Verbete* v = verbete(lista[i].categoria, lista[i].id);
        textoDraw(v->nome, x + 66, y + 3, 2, al_map_rgb(255, 215, 80));
        textoCaixa(v->texto, x + 66, y + 27, 444, 2, al_map_rgb(225, 228, 238));

        if (lista[i].categoria == AJUDA_COMANDO) marcasDeArma((Comando)lista[i].id, x + 466, y + 20);
    }
}

static void inimigosDraw(MenuCodigo* mc, ALLEGRO_BITMAP* folha) {

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR painel = al_map_rgb(48, 52, 66);

    //Cores dos desenhos
    al_draw_filled_rectangle(24, 96, 40, 112, al_map_rgb(220, 60, 50));
    textoDraw("perigoso", 48, 93, 2, branco);
    al_draw_filled_rectangle(180, 96, 196, 112, al_map_rgb(70, 180, 80));
    textoDraw("em bloco: seguro", 204, 93, 2, branco);

    if (nivelDosComandos(mc->nivel) >= NIVEL_TUDO) {      //o azul só aparece com o Seguir
        al_draw_filled_rectangle(440, 96, 456, 112, al_map_rgb(60, 120, 220));
        textoDraw("seguindo: inofensivo", 464, 93, 2, branco);
    }

    int n = 0;

    for (int i = 0; i < QUANTAS_FICHAS; i++) {
        const Ficha* f = &FICHAS[i];

        if (nivelDasFichas(mc->nivel) < f->nivel) continue;

        int x = 24 + (n % 2) * 522;
        int y = 128 + (n / 2) * 192;
        n++;

        al_draw_filled_rectangle(x, y, x + 510, y + 186, painel);

        al_draw_bitmap_region(folha, f->sx, f->sy, f->largura, f->altura,
            x + 42 - f->largura / 2, y + 100 - f->altura / 2, 0);

        textoDraw(f->nome, x + 96, y + 8, 2, al_map_rgb(255, 215, 80));

        int linha = 0;

        for (int j = 0; j < MAX_LINHAS_INIMIGO; j++) {
            if (f->linhas[j].texto == 0 || nivelDasFichas(mc->nivel) < f->linhas[j].nivel) continue;

            textoDraw(f->linhas[j].texto, x + 96, y + 42 + linha * 28, 2, al_map_rgb(225, 228, 238));
            linha++;
        }
    }
}

static void blocosDraw(MenuCodigo* mc, ALLEGRO_BITMAP* folha) {

    ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR painel = al_map_rgb(48, 52, 66);

    int paginas = paginasBlocos(nivelDasFichas(mc->nivel));
    if (mc->paginaBlocos >= paginas) mc->paginaBlocos = 0;

    //Páginas (só aparecem se houver mais de uma)
    for (int p = 0; p < paginas && paginas > 1; p++) {
        char numero[12];
        snprintf(numero, sizeof(numero), "%d", p + 1);

        int x = 24 + p * 70;
        al_draw_filled_rectangle(x, 88, x + 60, 122, p == mc->paginaBlocos ? al_map_rgb(80, 90, 125) : painel);
        textoCentro(numero, x + 30, 94, 2, branco);
    }

    //Cores da tecla F
    al_draw_rectangle(442, 97, 456, 111, al_map_rgb(255, 150, 30), 3);
    textoDraw("aceita programa", 464, 93, 2, branco);
    if (nivelDasFichas(mc->nivel) >= 8) {       //o amarelo aparece a partir da fase 8
        al_draw_rectangle(714, 97, 728, 111, al_map_rgb(250, 220, 40), 3);
        textoDraw("travado (tecla F)", 736, 93, 2, branco);
    }

    int n = 0;

    for (int i = 0; i < QUANTOS_BLOCOS; i++) {
        const Ficha* f = &BLOCOS[i];

        if (nivelDasFichas(mc->nivel) < f->nivel) continue;

        int posicao = n - mc->paginaBlocos * FICHAS_POR_PAGINA;
        n++;
        if (posicao < 0 || posicao >= FICHAS_POR_PAGINA) continue;

        int x = 24 + (posicao % 2) * 522;
        int y = 128 + (posicao / 2) * 192;

        al_draw_filled_rectangle(x, y, x + 510, y + 186, painel);

        //Desenho reduzido para caber em 80 x 140 (os pequenos ficam com o dobro do tamanho)
        float escala = 2;
        if (80.0f / f->largura < escala) escala = 80.0f / f->largura;
        if (140.0f / f->altura < escala) escala = 140.0f / f->altura;

        float largura = f->largura * escala;
        float altura = f->altura * escala;
        float dx = x + 46 - largura / 2;
        float dy = y + 100 - altura / 2;

        if (f->sx == SEM_DESENHO) {
            al_draw_filled_rectangle(dx, dy, dx + largura, dy + altura, al_map_rgba(250, 220, 40, 70));
            for (int k = 0; k < 4; k++) al_draw_line(dx + k * 20, dy + altura, dx + k * 20 + 20, dy, al_map_rgb(250, 220, 40), 3);
        }
        else al_draw_scaled_bitmap(folha, f->sx, f->sy, f->largura, f->altura, dx, dy, largura, altura, 0);

        textoDraw(f->nome, x + 96, y + 8, 2, al_map_rgb(255, 215, 80));

        int linha = 0;

        for (int j = 0; j < MAX_LINHAS_INIMIGO; j++) {
            if (f->linhas[j].texto == 0 || nivelDasFichas(mc->nivel) < f->linhas[j].nivel) continue;

            textoDraw(f->linhas[j].texto, x + 96, y + 42 + linha * 28, 2, al_map_rgb(225, 228, 238));
            linha++;
        }
    }
}

void guiaDraw(MenuCodigo* mc, ALLEGRO_BITMAP* bitmapMenu, ALLEGRO_BITMAP* inimigos, ALLEGRO_BITMAP* blocos) {
    folhaMenu = bitmapMenu;

    if (mc->aba == ABA_COMANDOS) legendaDraw(mc);
    if (mc->aba == ABA_INIMIGOS) inimigosDraw(mc, inimigos);
    if (mc->aba == ABA_BLOCOS) blocosDraw(mc, blocos);
}
