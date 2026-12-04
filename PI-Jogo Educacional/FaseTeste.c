#include "FaseTeste.h"
#include <allegro5/allegro.h>

//Tudo aqui é posicionado como no seu jogo:
//  gridX, gridY = quadrado do canto de cima à esquerda (começa em 1)
//  quantosX, quantosY = tamanho em quadrados de 36 pixels

Platform* criar(Montagem* f, int tipo, int gridX, int gridY, int quantosX, int quantosY) {

    Platform* pl = &f->objetos[f->quantosObjetos++];
    pl->tipo = tipo;
    platform(&f->jogo->width, &f->jogo->height, gridX, gridY, quantosX, quantosY, pl, f->jogo->bitmapBlocos);
    cenarioPlataforma(f->c, pl);
    return pl;
}

//Igual ao criar, mas aceita tiros da arma de blocos
Platform* criarProgramavel(Montagem* f, int tipo, int gridX, int gridY, int quantosX, int quantosY) {

    Platform* pl = criar(f, tipo, gridX, gridY, quantosX, quantosY);
    pl->programavel = true;
    return pl;
}

//A área quantosX x quantosY inclui o lança-chamas. angulo: 0 direita, 2 baixo, 4 esquerda, 6 cima
Platform* criarFirewall(Montagem* f, int gridX, int gridY, int quantosX, int quantosY, int angulo) {

    Platform* pl = criar(f, TIPO_FIREWALL, gridX, gridY, quantosX, quantosY);
    firewallMontar(pl, angulo);
    return pl;
}

Enemie* criarInimigo(Montagem* f, int tipo, int gridX, int gridY) {

    Enemie* e = &f->extras[f->quantosExtras++];
    enemie(&f->jogo->width, &f->jogo->height, tipo, gridX, gridY, e, f->jogo->bitmapInimigos);
    cenarioInimigo(f->c, e);
    return e;
}

//O humano fica em um lugar alto e seguro (gridY = quadrado da cabeça)
void colocarHumano(Montagem* f, int gridX, int gridY) {

    Player* humano = &f->c->jogador[f->c->quantosPlayers - 1];
    humano->x = 36 * gridX - 36;
    humano->y = 36 * gridY - 36;
}

//Tela 1: plataformas, ponte, piso frágil, botão + porta
static void tela1(Montagem* f) {

    //Plataforma que vai e volta entre os quadrados 4 e 10
    Platform* vaiEVolta = criarProgramavel(f, TIPO_MOVEL, 5, 10, 3, 1);
    vaiEVolta->vaiEVem = true;
    vaiEVolta->limiteMin = 36 * 3;
    vaiEVolta->limiteMax = 36 * 9;

    criarProgramavel(f, TIPO_MOVEL, 8, 15, 3, 1);       //plataforma parada

    //Ponte: começa com 1 quadrado e estica até 7, para a direita
    criar(f, 0, 14, 12, 1, 1);
    Platform* ponte = criarProgramavel(f, TIPO_PONTE, 15, 12, 1, 1);
    ponte->ladoPonte = 1;
    ponte->larguraMaxima = 36 * 7;

    criar(f, TIPO_FRAGIL, 23, 11, 4, 1);
    criarInimigo(f, INIMIGO_CAIXA, 23, 10);     //já pesa 1 em cima do piso frágil

    //Firewall que só apaga com os DOIS botões apertados
    Platform* fogo = criarFirewall(f, 24, 14, 1, 4, 2);
    criar(f, 0, 24, 13, 1, 1);
    Platform* botao = criar(f, TIPO_BOTAO, 18, 17, 1, 1);
    botao->ligacao = fogo;
    Platform* botao2 = criar(f, TIPO_BOTAO, 14, 17, 1, 1);
    botao2->ligacao = fogo;

    criarInimigo(f, INIMIGO_PATRULHA, 28, 17);

    criar(f, 0, 1, 7, 3, 1);
    colocarHumano(f, 2, 5);
}

//Tela 2: canhão, barreira, ventilador, esteira, mola, laser e espelho
static void tela2(Montagem* f) {

    Platform* canhao = criarProgramavel(f, TIPO_CANHAO, 6, 17, 1, 1);
    canhao->angulo = 6;                         //para cima

    criar(f, TIPO_BARREIRA, 12, 14, 1, 4);
    criar(f, 0, 12, 13, 1, 1);

    Platform* ventilador = criarProgramavel(f, TIPO_VENTILADOR, 14, 17, 2, 1);
    ventilador->angulo = 6;
    criar(f, 0, 17, 11, 4, 1);

    Platform* esteira = criarProgramavel(f, TIPO_ESTEIRA, 18, 17, 5, 1);
    esteira->ligado = true;
    esteira->sentido = -1;

    criar(f, TIPO_MOLA, 25, 17, 1, 1);

    criarProgramavel(f, TIPO_LASER, 2, 7, 1, 1);
    Platform* espelho = criarProgramavel(f, TIPO_ESPELHO, 10, 7, 1, 1);
    espelho->angulo = 1;                        //  "\" : manda o laser para baixo

    Platform* fogo = criarFirewall(f, 28, 14, 1, 4, 2);
    criar(f, 0, 28, 13, 1, 1);
    Platform* sensor = criar(f, TIPO_RECEPTOR, 10, 3, 1, 1);     //receptor do laser
    criar(f, 0, 10, 4, 1, 1);                                   //apoio do receptor
    sensor->ligacao = fogo;

    criar(f, 0, 23, 6, 3, 1);
    colocarHumano(f, 24, 4);
}

//Tela 3: gerador, ímã, teleportes, porta temporizada e os inimigos novos
static void tela3(Montagem* f) {

    Platform* gerador = criarProgramavel(f, TIPO_GERADOR, 6, 17, 1, 1);
    Platform* barreira = criar(f, TIPO_BARREIRA, 10, 14, 1, 4);
    criar(f, 0, 10, 13, 1, 1);
    gerador->bateria = 5;
    gerador->ligacao = barreira;

    criarProgramavel(f, TIPO_IMA, 13, 12, 2, 1);
    criarInimigo(f, INIMIGO_CAIXA, 13, 17);

    criar(f, 0, 3, 10, 5, 1);
    Platform* entrada = criar(f, TIPO_TELEPORTE, 17, 16, 1, 2);
    Platform* saida = criar(f, TIPO_TELEPORTE, 4, 8, 1, 2);
    saida->angulo = 1;                          //usa o segundo desenho de portal
    entrada->ligacao = saida;
    saida->ligacao = entrada;

    criarProgramavel(f, TIPO_PORTA_TEMPO, 20, 15, 2, 3);    //desenho de 54 x 108
    criar(f, 0, 20, 13, 2, 2);

    criarInimigo(f, INIMIGO_CARREGADOR, 23, 16);
    criarInimigo(f, INIMIGO_CAIXA, 25, 17);
    criarInimigo(f, INIMIGO_BLINDADO, 28, 16);

    criarInimigo(f, INIMIGO_DRONE, 13, 4);

    criar(f, 0, 23, 10, 6, 1);
    criarInimigo(f, INIMIGO_SENTINELA, 26, 8);

    //(mais baixo que o drone, que patrulha na linha 4)
    criar(f, 0, 1, 7, 2, 1);
    colocarHumano(f, 1, 5);
}

void faseTesteMontar(Cenario* c, int subfase, Game* jogo, Platform* nascimento, Platform objetos[], Enemie extras[]) {

    Montagem f = { c, jogo, objetos, extras, 0, 0 };

    nascimento->tipo = 4;
    platform(&jogo->width, &jogo->height, 1, 17, 1, 1, nascimento, jogo->bitmapBlocos);
    cenarioPlataforma(c, nascimento);

    criar(&f, 0, 1, 18, 30, 3);     //chão

    if (subfase == 1) tela1(&f);
    if (subfase == 2) tela2(&f);
    if (subfase == 3) tela3(&f);
}
