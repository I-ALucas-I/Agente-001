#include "Fases.h"
#include "FaseTeste.h"
#include <allegro5/allegro.h>
#include <stdlib.h>

//--------------------------------------------------
//  As 15 fases (3 telas cada)
//
//  A grid é a mesma do seu jogo: 30 x 20 quadrados de 36 pixels.
//  O chão normal começa na linha 18 (topo em y = 612).
//  Do chão o jogador sobe 3 quadrados com um pulo; a mola joga uns 4 quadrados e meio.
//
//  Da fase 6 em diante as telas usam três regras para exigir lógica:
//    - limite de blocos por programa (faseLimiteBlocos);
//    - programa travado: o primeiro tiro trava o programa daquela arma (faseTravaPrograma),
//      então o mesmo programa precisa servir para alvos diferentes;
//    - valores sorteados a cada tentativa (cargas dos geradores, alturas, obstáculos).
//--------------------------------------------------

//Orçamento: solução mais econômica das 3 telas + folga
//(fases 1-5: +4 cargas, sem robô de folga; 6-10: +3 cargas e +1 robô; 11-15: +2 e +1).
//Fases 4 e 5: só os robôs que as telas com plataforma de nascimento pedem.
//A fase 8 não tem robô de folga: o robô preso precisa ser programado.
//As fases 7, 13 e 14 não têm robôs: um robô deixado no botão pularia o desafio
static const InfoFase INFO[QUANTAS_FASES] = {
    { "Meu primeiro comando",           0, 10, 0 },
    { "Dando ordens aos objetos",       0, 5, 9 },
    { "A ordem importa",                0, 4, 9 },
    { "Trabalho em equipe",             2, 6, 7 },
    { "Missão de infiltração",          1, 7, 7 },
    { "E se...?",                       1, 4, 6 },
    { "Dois caminhos",                  0, 4, 6 },
    { "Leia o ambiente",                2, 6, 8 },
    { "Decisão dentro de decisão",      0, 5, 3 },
    { "Agente sob pressão",             2, 6, 7 },
    { "Quantas vezes?",                 1, 3, 8 },
    { "Sincronia",                      2, 5, 7 },
    { "Até acabar",                     0, 3, 7 },
    { "Qual laço usar?",                0, 3, 8 },
    { "Operação final",                 2, 4, 11 }
};

const InfoFase* faseInfo(int fase) {
    if (fase < 1) fase = 1;
    if (fase > QUANTAS_FASES) fase = QUANTAS_FASES;
    return &INFO[fase - 1];
}

//Limite de blocos e programa travado de cada tela (fases 6 a 15)
static const int LIMITE[QUANTAS_FASES][TELAS_POR_FASE] = {
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 },
    { 0, 0, 0 },        // 6 (telas novas do fases.txt: sem limite)
    { 0, 0, 0 },        // 7 (telas novas do fases.txt: sem limite)
    { 0, 0, 0 },        // 8
    { 0, 0, 0 },        // 9
    { 6, 5, 6 },        // 10
    { 2, 3, 4 },        // 11
    { 3, 3, 5 },        // 12
    { 2, 3, 5 },        // 13
    { 3, 5, 4 },        // 14
    { 5, 4, 2 }         // 15
};

static const bool TRAVA[QUANTAS_FASES][TELAS_POR_FASE] = {
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 }, 
    { 0, 0, 0 },
    { 0, 0, 0 },        // 6
    { 0, 0, 0 },        // 7
    { 0, 0, 0 },        // 8
    { 0, 0, 0 },        // 9
    { 1, 1, 1 },        // 10
    { 0, 1, 0 },        // 11
    { 0, 1, 1 },        // 12
    { 1, 1, 1 },        // 13
    { 0, 1, 1 },        // 14
    { 1, 0, 1 }         // 15
};

int faseLimiteBlocos(int fase, int tela) {
    if (fase < 1 || fase > QUANTAS_FASES || tela < 1 || tela > TELAS_POR_FASE) return 0;
    return LIMITE[fase - 1][tela - 1];
}

bool faseTravaPrograma(int fase, int tela) {
    if (fase < 1 || fase > QUANTAS_FASES || tela < 1 || tela > TELAS_POR_FASE) return false;
    return TRAVA[fase - 1][tela - 1];
}

//Número sorteado de a até b (muda a cada tentativa)
static int sorteio(int a, int b) {
    return a + rand() % (b - a + 1);
}

static int ladoSorteado(void) {
    return rand() % 2 == 0 ? 1 : -1;
}

//--------------------------------------------------
//  Peças usadas em várias telas
//--------------------------------------------------

//Pedaço de chão entre as colunas de e ate (fora disso é buraco)
static void chao(Montagem* f, int de, int ate) {
    criar(f, 0, de, 18, ate - de + 1, 3);
}

static void chaoInteiro(Montagem* f) {
    chao(f, 1, 30);
}

//Bloco de terra que sobe do chão até a altura pedida
static void morro(Montagem* f, int coluna, int largura, int altura) {
    criar(f, 0, coluna, 18 - altura, largura, altura);
}

//Plataforma de madeira com o topo na linha pedida, desenhada até o chão (linhaChao).
//Só o topo segura: por baixo e pelos lados dá para passar, e os tiros atravessam
static void madeira(Montagem* f, int coluna, int linha, int largura, int linhaChao) {
    criar(f, TIPO_MADEIRA, coluna, linha, largura, linhaChao - linha);
}

//Parede do teto ao chão
static void parede(Montagem* f, int coluna) {
    criar(f, 0, coluna, 1, 1, 17);
}

//Mola apoiada em cima do chão: linhaChao é a linha do topo do chão onde ela fica
static void mola(Montagem* f, int coluna, int linhaChao) {
    criar(f, TIPO_MOLA, coluna, linhaChao - 1, 1, 1);
}

//Fila de espinhos a partir do quadrado (coluna, linha). angulo = para onde as pontas apontam:
//6 cima e 2 baixo crescem para a direita; 0 direita e 4 esquerda crescem para baixo.
//Não aceitam programa: só giram aqui, na montagem
static Platform* espinhos(Montagem* f, int coluna, int linha, int quantos, int angulo) {
    bool deitado = angulo == 2 || angulo == 6;
    Platform* e = criar(f, TIPO_ESPINHO, coluna, linha, deitado ? quantos : 1, deitado ? 1 : quantos);
    espinhoMontar(e, angulo);
    return e;
}

//Parede até o alto com uma passagem de 4 quadrados embaixo
static Platform* portaoBarreira(Montagem* f, int coluna) {
    criar(f, 0, coluna, 1, 1, 13);
    return criar(f, TIPO_BARREIRA, coluna, 14, 1, 4);
}

static Platform* portaoFirewall(Montagem* f, int coluna) {
    criar(f, 0, coluna, 1, 1, 13);
    return criarFirewall(f, coluna, 14, 1, 4, 2);       //lança-chamas no alto
}

//A porta temporizada tem 3 quadrados de altura
static Platform* portaoTempo(Montagem* f, int coluna) {
    criar(f, 0, coluna, 1, 2, 14);
    return criarProgramavel(f, TIPO_PORTA_TEMPO, coluna, 15, 2, 3);
}

//Coluna de fogo sem botão: nunca apaga. O lança-chamas fica no chão e as chamas
//sobem 3 quadrados: dá para pular por cima (de um morro ou com a mola) e o tiro atravessa
static Platform* fogoEterno(Montagem* f, int coluna) {
    return criarFirewall(f, coluna, 15, 1, 3, 6);
}

static Platform* botao(Montagem* f, int coluna, int linha, Platform* alvo) {
    Platform* b = criar(f, TIPO_BOTAO, coluna, linha, 1, 1);
    b->ligacao = alvo;
    return b;
}

//Receptor de laser: placa no fundo do quadrado que só liga com o laser vindo de cima.
//Precisa de um bloco embaixo para ficar apoiada
static Platform* receptor(Montagem* f, int coluna, int linha, Platform* alvo) {
    Platform* r = criar(f, TIPO_RECEPTOR, coluna, linha, 1, 1);
    r->ligacao = alvo;
    return r;
}

//Receptor de lado: a placa fica em pé no lado direito do quadrado e recebe o raio que vem da esquerda
static Platform* receptorDeLado(Montagem* f, int coluna, int linha, Platform* alvo) {
    Platform* r = receptor(f, coluna, linha, alvo);
    r->x = (coluna - 1) * 36 + 21;
    r->y = (linha - 1) * 36;
    r->largura = 15;
    r->altura = 36;
    r->angulo = 4;
    return r;
}

//Liga o botão (ou receptor) a mais um alvo: fogo, porta temporizada ou ponte
static void ligarTambem(Platform* botao, Platform* alvo) {
    if (botao->quantasLigacoes < MAX_LIGACOES) botao->outrasLigacoes[botao->quantasLigacoes++] = alvo;
}

static Platform* movel(Montagem* f, int coluna, int linha, int largura) {
    return criarProgramavel(f, TIPO_MOVEL, coluna, linha, largura, 1);
}

//Anda sozinha entre as colunas de e ate (posição do canto esquerdo)
static Platform* vaiEVem(Montagem* f, int coluna, int linha, int largura, int de, int ate) {
    Platform* pl = movel(f, coluna, linha, largura);
    pl->vaiEVem = true;
    pl->limiteMin = 36 * de - 36;
    pl->limiteMax = 36 * ate - 36;
    return pl;
}

//Base de grama + ponte retrátil que cresce para a direita (Ativar estica, Desativar recolhe)
static Platform* ponte(Montagem* f, int coluna, int linha, int maximo) {
    Platform* p = criarProgramavel(f, TIPO_PONTE, coluna, linha, 1, 1);
    p->ladoPonte = 1;
    p->larguraMaxima = 36 * maximo;
    return p;
}

//Ponte em pé: a base fica no quadrado (coluna, linha) e ela cresce para baixo (lado 1) ou para cima (-1),
//até "maximo" quadrados contando a base. Ela para antes de bater em bloco ou em alguém
static Platform* ponteEmPe(Montagem* f, int coluna, int linha, int lado, int maximo) {
    Platform* p = criarProgramavel(f, TIPO_PONTE, coluna, linha, 1, 1);
    p->ladoPonteY = lado;
    p->x += 9;                      //a parte que colide tem 18 de largura, no meio do quadrado
    p->largura = 18;
    p->altura = 36;
    p->larguraMaxima = 36 * maximo;
    return p;
}

//Ponte que já começa esticada: os botões ligados a ela recolhem (e, soltos, ela estica de novo)
static Platform* ponteEsticada(Platform* p) {
    p->invertido = true;
    if (p->ladoPonteY != 0) {
        if (p->ladoPonteY < 0) p->y -= p->larguraMaxima - p->altura;
        p->altura = p->larguraMaxima;
    }
    else {
        if (p->ladoPonte < 0) p->x -= p->larguraMaxima - p->largura;
        p->largura = p->larguraMaxima;
    }
    return p;
}

static Platform* esteira(Montagem* f, int coluna, int linha, int largura, int sentido, int segundos) {
    Platform* e = criarProgramavel(f, TIPO_ESTEIRA, coluna, linha, largura, 1);
    e->ligado = true;
    e->sentido = sentido;
    e->periodo = segundos * TICKS_POR_SEGUNDO;      //0 = não muda de lado sozinha
    return e;
}

static Platform* canhao(Montagem* f, int coluna, int linha, int angulo) {
    Platform* pl = criarProgramavel(f, TIPO_CANHAO, coluna, linha, 1, 1);
    pl->angulo = angulo;
    return pl;
}

static Platform* ventilador(Montagem* f, int coluna, int linha) {
    Platform* v = criarProgramavel(f, TIPO_VENTILADOR, coluna, linha, 2, 1);
    v->angulo = 6;                  //soprando para cima
    return v;
}

static Platform* gerador(Montagem* f, int coluna, int linha, int bateria, Platform* barreira) {
    Platform* g = criarProgramavel(f, TIPO_GERADOR, coluna, linha, 1, 1);
    g->bateria = bateria > MAX_BATERIA ? MAX_BATERIA : bateria;
    g->ligacao = barreira;
    return g;
}

static Platform* ima(Montagem* f, int coluna, int linha) {
    return criarProgramavel(f, TIPO_IMA, coluna, linha, 2, 1);
}

//Laser preso no teto (ou numa parede). Ligado, mata quem atravessar o raio
static Platform* laser(Montagem* f, int coluna, int linha, int angulo, bool ligado) {
    Platform* l = criarProgramavel(f, TIPO_LASER, coluna, linha, 1, 1);
    l->angulo = angulo;
    l->ligado = ligado;
    return l;
}

//Laser no teto apontando para baixo, com o suporte de terra acima dele
//Espelho no quadrado (coluna, linha). angulo 0 = "/" e 1 = "\\" (o laser da esquerda desce)
static Platform* espelho(Montagem* f, int coluna, int linha, int angulo) {
    Platform* e = criarProgramavel(f, TIPO_ESPELHO, coluna, linha, 1, 1);
    e->angulo = angulo;
    return e;
}

static Platform* laserDoTeto(Montagem* f, int coluna, int linha, bool ligado) {
    criar(f, 0, coluna, 1, 1, linha - 1);
    return laser(f, coluna, linha, 2, ligado);
}

//Par de teleportes (1 x 2). Entrar em um leva ao outro, e o contrário também
static void teleporte(Montagem* f, int colunaA, int linhaA, int colunaB, int linhaB) {
    Platform* a = criar(f, TIPO_TELEPORTE, colunaA, linhaA, 1, 2);
    Platform* b = criar(f, TIPO_TELEPORTE, colunaB, linhaB, 1, 2);
    b->angulo = 1;                  //segundo desenho de portal
    a->ligacao = b;
    b->ligacao = a;
}

//Área de interferência: tiros que entram nela se perdem
static void bloqueio(Montagem* f, int coluna, int linha, int largura, int altura) {
    criar(f, TIPO_BLOQUEIO, coluna, linha, largura, altura);
}

//Objeto que não aceita programa (borda amarela com a tecla F)
static Platform* travado(Platform* pl) {
    pl->programavel = false;
    return pl;
}

//Fogo ao contrário: fica apagado e acende enquanto os botões dele estiverem apertados
static Platform* invertido(Platform* fogo) {
    fogo->invertido = true;
    fogo->aberto = true;        //já começa apagado
    return fogo;
}

//Inimigo virado para a esquerda (-1) ou direita (1)
static Enemie* inimigo(Montagem* f, int tipo, int coluna, int linha, int lado) {
    Enemie* e = criarInimigo(f, tipo, coluna, linha);
    e->velocidade = e->velocidade * lado;
    return e;
}

//Fábrica de inimigos (2 x 2): solta uma patrulha pela boca a cada "segundos", gastando 1 de bateria (até 5).
//lado: 1 boca para a direita, -1 espelhada (boca para a esquerda). Só espelha aqui, na montagem.
//reserva: quantas patrulhas dela podem estar na tela ao mesmo tempo; as que caem num buraco voltam
static Platform* fabrica(Montagem* f, int coluna, int linha, int lado, int bateria, int segundos, int reserva) {
    Platform* fb = criarProgramavel(f, TIPO_FABRICA, coluna, linha, 2, 2);
    fb->sentido = lado;
    fb->bateria = bateria > MAX_BATERIA ? MAX_BATERIA : bateria;
    fb->ligado = true;
    fb->periodo = segundos * TICKS_POR_SEGUNDO;
    fb->relogio = fb->periodo;          //a primeira sai logo

    for (int i = 0; i < reserva; i++) {
        Enemie* e = criarInimigo(f, INIMIGO_PATRULHA, coluna, linha);
        e->origem = fb;
        e->y = 720 + 200;               //esperando fora da tela, como quem cai num buraco
        e->velocidade = 0;
        e->parado = true;
    }
    return fb;
}

//Sentinela que já começa replicadora, com o braço no ângulo pedido (0 direita, 2 baixo, 4 esquerda,
//6 cima, como o canhão). Serve para montar reações em cadeia
static Enemie* sentinelaReplicadora(Montagem* f, int coluna, int linha, int angulo) {
    Enemie* s = criarInimigo(f, INIMIGO_SENTINELA, coluna, linha);
    s->replicador = true;
    s->anguloArma = angulo;
    return s;
}

//Drone que patrulha de cima para baixo: bate em cima ou embaixo e volta.
//lado: -1 começa subindo, 1 começa descendo
static Enemie* droneVertical(Montagem* f, int coluna, int linha, int lado) {
    Enemie* d = criarInimigo(f, INIMIGO_DRONE, coluna, linha);
    d->vertical = true;
    d->sentidoY = lado;
    d->velocidade = 0;
    return d;
}

//A tela fica sem a plataforma de nascimento dos robôs (fase sem robôs)
static void semNascimento(Montagem* f) {
    f->semNascimento = true;
}

//Plataforma de nascimento (3 de largura) com o canto esquerdo no quadrado (coluna, linha).
//Sem chamar, ela fica em (1, 17)
static void nascimentoEm(Montagem* f, int coluna, int linha) {
    f->nascimentoColuna = coluna;
    f->nascimentoLinha = linha;
}

//Placa de fim no quadrado (coluna, linha). Com uma placa posta à mão, a da tela 3 não é criada sozinha
static void placa(Montagem* f, int coluna, int linha) {
    criar(f, TIPO_PLACA, coluna, linha, 1, 1);
}

//Lugar alto e seguro onde o humano começa. Também é a parede esquerda
//da área onde os inimigos patrulham
static void poleiro(Montagem* f) {
    morro(f, 5, 3, 3);
    colocarHumano(f, 6, 13);
}

static void humanoNoChao(Montagem* f) {
    colocarHumano(f, 5, 16);
}

//Laser no alto, espelho e um sensor embaixo do espelho
static void laserEEspelho(Montagem* f, int colunaEspelho, Platform* alvo) {
    criarProgramavel(f, TIPO_LASER, 3, 5, 1, 1);
    criarProgramavel(f, TIPO_ESPELHO, colunaEspelho, 5, 1, 1);      //começa em "/"
    receptor(f, colunaEspelho, 9, alvo);
    criar(f, 0, colunaEspelho, 10, 1, 1);       //o raio para aqui
}

//Fundo de madeira para dar profundidade (fica atrás do que vier depois)
static void fundoMadeira(Montagem* f, int coluna, int linha, int largura) {
    madeira(f, coluna, linha, largura, 18);
}

//--------------------------------------------------
//  Fases 1 a 9: montadas a partir do fases.txt
//
//  Regras de construção:
//  - cada grupo de terra que cabe num retângulo é um criar só, sem buraco por dentro;
//  - terra ou madeira encostada numa borda passa 5 quadrados para fora da tela
//    (coluna -4 na esquerda, até a 35 na direita, linha -4 em cima, até a 25 embaixo).
//--------------------------------------------------

//--------------------------------------------------
//  Fase 1: Transformar. Sem robôs: as patrulhas e os drones viram degraus
//--------------------------------------------------

static void fase1(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //dois espaços de 7 com uma patrulha em cada; do 2º em diante, 3 mais alto
        criar(f, 0, -4, 17, 19, 9);     //chão na linha 17
        criar(f, 0, 15, 14, 21, 12);    //do 2º espaço em diante o chão sobe 3 (linha 14)
        criar(f, 0, 2, 13, 3, 4);       //morros de 4 acima do chão
        colocarHumano(f, 3, 11);
        inimigo(f, INIMIGO_PATRULHA, 8, 16, 1);
        criar(f, 0, 12, 13, 3, 4);
        inimigo(f, INIMIGO_PATRULHA, 18, 13, 1);
        criar(f, 0, 22, 10, 14, 4);     //4 acima do chão mais alto: topo na linha 10
        placa(f, 29, 9);
    }
    if (tela == 2) {            //descer 7, passar embaixo do teto e subir o morro de 4
        criar(f, 0, -4, 10, 12, 16);    //morro de início, topo na linha 10 (onde a tela 1 termina)
        colocarHumano(f, 3, 8);
        criar(f, 0, 8, 17, 9, 9);       //chão do espaço de 9, 7 abaixo
        criar(f, 0, 10, -4, 5, 19);     //teto até a linha 14 (2 livres até o chão)
        inimigo(f, INIMIGO_PATRULHA, 12, 16, 1);
        criar(f, 0, 17, 13, 19, 13);    //morro de 4 até o fim da tela
        placa(f, 29, 12);
    }
    if (tela == 3) {            //buraco de 15: os drones viram degraus até a madeira, 7 acima
        criar(f, 0, -4, 13, 10, 13);    //plataforma de início, topo na linha 13 (onde a tela 2 termina)
        colocarHumano(f, 3, 11);
        inimigo(f, INIMIGO_DRONE, 8, 10, 1);
        inimigo(f, INIMIGO_DRONE, 13, 8, -1);
        inimigo(f, INIMIGO_DRONE, 17, 6, 1);
        madeira(f, 21, 6, 15, 26);      //até o fim da tela, desenhada até o fundo
        placa(f, 29, 5);
    }
}

//--------------------------------------------------
//  Fase 2: Mover e Parar
//--------------------------------------------------

static void fase2(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //desce da madeira para a plataforma e leva até o bloco de terra
        madeira(f, -4, 6, 14, 26);
        colocarHumano(f, 2, 4);
        movel(f, 12, 12, 4);
        criar(f, 0, 20, 10, 16, 16);
    }
    if (tela == 2) {            //duas plataformas: uma em cima da cabeça e outra virada para a esquerda
        criar(f, 0, -4, 14, 11, 12);
        criar(f, 0, 7, 16, 4, 10);
        colocarHumano(f, 2, 12);
        movel(f, 1, 10, 5);
        movel(f, 20, 13, 5)->sentido = -1;
        criar(f, 0, 25, 5, 11, 21);
    }
    if (tela == 3) {            //desce do paredão, a patrulha vira degrau até as madeiras
        criar(f, 0, -4, 5, 10, 21);
        criar(f, 0, 6, 18, 30, 8);
        colocarHumano(f, 2, 3);
        madeira(f, 17, 14, 5, 18);
        madeira(f, 22, 11, 14, 18);
        criar(f, 0, 28, 12, 1, 6);      //pilar embaixo da madeira (prende a patrulha)
        inimigo(f, INIMIGO_PATRULHA, 26, 17, 1);
    }
}

//--------------------------------------------------
//  Fase 3: Girar, Ativar e Desativar
//--------------------------------------------------

static void fase3(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //plataforma no nível do chão e madeira lá no alto
        criar(f, 0, -4, 15, 12, 11);
        colocarHumano(f, 2, 13);
        movel(f, 8, 15, 4);
        madeira(f, 25, 9, 11, 26);
    }
    if (tela == 2) {            //passar por baixo do U e subir sem pisar nos espinhos
        madeira(f, -4, 9, 11, 26);
        colocarHumano(f, 2, 7);
        movel(f, 1, 15, 4);
        criar(f, 0, 14, -4, 1, 16);     //U pendurado no teto (por dentro é vazio)
        criar(f, 0, 20, -4, 1, 16);
        criar(f, 0, 15, 11, 5, 1);
        criar(f, 0, 26, 8, 10, 18);
        espinhos(f, 26, 7, 5, 6);
    }
    if (tela == 3) {            //o canhão vai em cima da plataforma e derruba a barreira
        madeira(f, -4, 6, 12, 26);
        colocarHumano(f, 2, 4);
        movel(f, 6, 12, 4);
        canhao(f, 9, 11, 6);
        criar(f, 0, 12, -4, 1, 13);     //U pendurado no teto (por dentro é vazio)
        criar(f, 0, 17, -4, 1, 13);
        criar(f, 0, 13, 8, 4, 1);
        criar(f, 0, 18, 3, 18, 1);      //teto fino até a borda direita
        criar(f, TIPO_BARREIRA, 23, 4, 1, 17);
    }
}

//--------------------------------------------------
//  Fase 4: robôs, Andar e Pular
//--------------------------------------------------

static void fase4(Montagem* f, int tela) {

    if (tela == 1) {            //um robô sobe na plataforma e segura o botão que apaga o fogo
        criar(f, 0, -4, 18, 40, 8);
        nascimentoEm(f, 4, 17);
        colocarHumano(f, 2, 16);
        movel(f, 10, 17, 6);
        madeira(f, 16, 9, 20, 18);
        botao(f, 21, 8, criarFirewall(f, 21, 10, 1, 8, 2));
    }
    if (tela == 2) {            //o robô preso anda até o botão; o canhão derruba a barreira
        semNascimento(f);
        criar(f, 0, -4, 18, 20, 1);
        colocarHumano(f, 2, 16);
        canhao(f, 14, 17, 4);
        movel(f, 16, 18, 4);
        madeira(f, 16, 9, 20, 26);
        Platform* fogo = criarFirewall(f, 23, 10, 1, 11, 2);
        criar(f, TIPO_BARREIRA, 26, 10, 1, 8);
        botao(f, 26, 8, fogo);
    }
    if (tela == 3) {            //o robô vira degrau para subir no paredão
        criar(f, 0, -4, 18, 20, 8);
        nascimentoEm(f, 6, 17);
        colocarHumano(f, 2, 16);
        criar(f, 0, 16, 13, 20, 13);
    }
}

//--------------------------------------------------
//  Fase 5: infiltração
//--------------------------------------------------

static void fase5(Montagem* f, int tela) {

    if (tela == 1) {            //plataforma e drone até a madeira
        semNascimento(f);
        criar(f, 0, -4, 18, 14, 8);
        colocarHumano(f, 2, 16);
        movel(f, 11, 16, 4);
        madeira(f, 16, 9, 20, 26);
        inimigo(f, INIMIGO_DRONE, 22, 12, 1);
    }
    if (tela == 2) {            //botão de um lado do fogo, robô preso do outro
        semNascimento(f);
        madeira(f, -4, 9, 16, 26);
        colocarHumano(f, 2, 7);
        criar(f, 0, 13, -4, 3, 7);      //bloco do teto, com o lança-chamas logo embaixo
        botao(f, 8, 8, criarFirewall(f, 14, 3, 1, 18, 2));
        movel(f, 16, 9, 5);
    }
    if (tela == 3) {            //patrulha, plataforma presa no vão e o paredão
        criar(f, 0, -4, 16, 18, 10);
        nascimentoEm(f, 4, 15);
        colocarHumano(f, 2, 14);
        inimigo(f, INIMIGO_PATRULHA, 11, 15, 1);
        movel(f, 14, 16, 4);
        criar(f, 0, 11, -4, 1, 15);     //U pendurado no teto (por dentro é vazio)
        criar(f, 0, 15, -4, 1, 15);
        criar(f, 0, 12, 10, 3, 1);
        criar(f, 0, 18, 7, 18, 19);
    }
}

//--------------------------------------------------
//  Fase 6: se (parado, ligado, direção)
//--------------------------------------------------

static void fase6(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //três lasers desviados para baixo pelos espelhos
        criar(f, 0, -4, 8, 10, 1);
        criar(f, 0, -4, 18, 40, 8);
        colocarHumano(f, 2, 16);
        laser(f, 1, 2, 0, true);
        laser(f, 1, 4, 0, true);
        laser(f, 1, 6, 0, true);
        espelho(f, 20, 2, 1);
        espelho(f, 15, 4, 1);
        espelho(f, 10, 6, 1);
        movel(f, 28, 13, 3)->sentido = -1;
    }
    if (tela == 2) {            //o robô já começa em cima da madeira; o botão apaga o fogo embaixo dela
        criar(f, 0, -4, 18, 40, 8);
        colocarHumano(f, 2, 16);
        madeira(f, 12, 10, 8, 18);
        madeira(f, 24, 10, 12, 18);
        botao(f, 29, 9, criarFirewall(f, 28, 11, 1, 7, 2));
        inimigo(f, INIMIGO_DRONE, 21, 13, 1);
    }
    if (tela == 3) {            //caixa, botão e carregador desligado em cima do bloco de terra
        criar(f, 0, 10, -4, 1, 15);
        criar(f, 0, -4, 10, 14, 1);
        criar(f, 0, 15, 10, 7, 3);      //bloco de terra cheio
        criar(f, 0, -4, 18, 40, 8);
        colocarHumano(f, 3, 16);
        Enemie* carregador = inimigo(f, INIMIGO_CARREGADOR, 15, 8, 1);
        carregador->parado = true;
        carregador->inofensivo = true;
        criarInimigo(f, INIMIGO_CAIXA, 16, 9);
        botao(f, 17, 9, criarFirewall(f, 20, 13, 1, 5, 2));
        inimigo(f, INIMIGO_DRONE, 13, 10, 1);
    }
}

//--------------------------------------------------
//  Fase 7: se / senão e Inverter
//--------------------------------------------------

static void fase7(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //robô preso, mola na beira do chão e o poço com chão lá embaixo
        criar(f, 0, -4, 16, 20, 10);
        colocarHumano(f, 4, 14);
        mola(f, 14, 16);
        criar(f, 0, 15, 11, 3, 1);
        criar(f, 0, 19, -4, 17, 16);    //vai até a borda de cima
        criar(f, 0, 21, 19, 15, 7);
    }
    if (tela == 2) {            //o blindado e o piso frágil; dois botões (2) apagam o fogo, um botão (1) baixa a ponte
        criar(f, 0, -4, 18, 40, 8);
        colocarHumano(f, 2, 16);
        criar(f, TIPO_FRAGIL, 1, 7, 5, 1);
        criar(f, 0, 6, 7, 13, 1);
        criar(f, 0, 19, 6, 1, 2);
        criar(f, 0, 6, 8, 3, 5);
        criar(f, 0, 24, 7, 12, 1);
        madeira(f, -4, 12, 10, 18);
        Platform* fogo = criarFirewall(f, 29, 8, 1, 10, 2);
        botao(f, 1, 11, fogo);
        botao(f, 2, 11, fogo);
        botao(f, 29, 6, ponteEsticada(ponteEmPe(f, 7, 1, 1, 6)));     //começa abaixada; o botão 1 levanta
        inimigo(f, INIMIGO_BLINDADO, 10, 5, 1);
    }
    if (tela == 3) {            //três lasers, seis espelhos e três receptores (1) ligados ao mesmo fogo
        criar(f, 0, -4, 18, 40, 8);
        criar(f, 0, 27, -4, 1, 12);
        criar(f, 0, 28, 7, 8, 1);
        colocarHumano(f, 2, 16);
        laser(f, 1, 3, 0, true);
        laser(f, 1, 5, 0, true);
        laser(f, 1, 7, 0, true);
        espelho(f, 21, 3, 0);
        espelho(f, 12, 5, 0);
        espelho(f, 21, 6, 1);
        espelho(f, 8, 7, 1);
        espelho(f, 12, 8, 0);
        espelho(f, 17, 8, 1);
        Platform* fogo = criarFirewall(f, 28, 8, 1, 10, 2);
        receptor(f, 8, 17, fogo);
        receptor(f, 17, 17, fogo);
        receptorDeLado(f, 26, 6, fogo);
    }
}

//--------------------------------------------------
//  Fase 8: ímã, esteira, ventilador, drones e ponte
//--------------------------------------------------

static void fase8(Montagem* f, int tela) {

    if (tela == 1) {            //ímã embaixo da plataforma, esteira até o ventilador e a ponte em pé no chão
        semNascimento(f);
        criar(f, 0, -4, 18, 26, 8);
        criar(f, 0, 22, 19, 14, 7);
        criar(f, 0, 23, 18, 13, 1);
        madeira(f, -4, 8, 10, 18);
        colocarHumano(f, 2, 16);
        criar(f, 0, 4, 15, 3, 3);       //bloco de terra cheio
        botao(f, 2, 7, ponteEsticada(ponteEmPe(f, 22, 18, -1, 18)));  //começa levantada; o botão abaixa
        movel(f, 14, 3, 4);
        ima(f, 15, 4);
        esteira(f, 7, 17, 8, 1, 0);
        criarInimigo(f, INIMIGO_CAIXA, 7, 16);     //caixa em cima da esteira
        ventilador(f, 15, 17);
    }
    if (tela == 2) {            //três drones e três botões ligados à porta temporizada
        semNascimento(f);
        criar(f, 0, -4, 18, 40, 8);
        criar(f, 0, 24, -4, 1, 19);
        criar(f, 0, 25, 14, 11, 1);
        colocarHumano(f, 2, 16);
        Platform* porta = criarProgramavel(f, TIPO_PORTA_TEMPO, 26, 15, 1, 3);
        botao(f, 8, 17, porta);
        botao(f, 14, 17, porta);
        botao(f, 23, 9, porta);
        inimigo(f, INIMIGO_DRONE, 7, 8, 1);
        inimigo(f, INIMIGO_DRONE, 9, 6, 1);
        inimigo(f, INIMIGO_DRONE, 17, 5, 1);
    }
    if (tela == 3) {            //fila de ímãs, botão lá no alto e a ponte sobre o buraco
        criar(f, 0, -4, 17, 10, 9);
        criar(f, 0, 6, 18, 2, 8);
        criar(f, 0, 21, 18, 15, 8);
        nascimentoEm(f, 1, 16);
        colocarHumano(f, 5, 15);
        madeira(f, 3, 13, 4, 17);
        for (int coluna = 7; coluna <= 23; coluna += 2) ima(f, coluna, 6)->ligado = true;     //já começam ligados
        madeira(f, 23, 10, 7, 18);
        botao(f, 27, 9, ponte(f, 8, 18, 13));
    }
}

//--------------------------------------------------
//  Fase 9: porta temporizada, mola, ponte, fábrica, teleporte e piso frágil
//--------------------------------------------------

static void fase9(Montagem* f, int tela) {

    semNascimento(f);

    if (tela == 1) {            //robô preso e botão lá em cima; porta no ar em cima do buraco
        criar(f, 0, -4, 18, 12, 8);
        madeira(f, 8, 18, 3, 26);
        criar(f, 0, 17, 18, 19, 8);
        colocarHumano(f, 2, 16);
        mola(f, 10, 18);
        criar(f, 0, 3, 5, 8, 1);
        botao(f, 9, 4, criarProgramavel(f, TIPO_PORTA_TEMPO, 13, 10, 1, 3));
    }
    if (tela == 2) {            //botão 1 abre a porta, botão 2 estica a ponte para a esquerda
        criar(f, 0, -4, 18, 12, 8);
        madeira(f, 8, 18, 4, 26);
        criar(f, 0, 20, 19, 1, 7);
        criar(f, 0, 21, 18, 15, 8);
        colocarHumano(f, 3, 16);
        mola(f, 10, 18);
        botao(f, 1, 17, criarProgramavel(f, TIPO_PORTA_TEMPO, 13, 10, 1, 3));
        madeira(f, 13, 13, 5, 26);
        Platform* ponte2 = ponte(f, 20, 18, 9);
        ponte2->ladoPonte = -1;
        botao(f, 16, 12, ponte2);
    }
    if (tela == 3) {            //fábrica de patrulhas, teleportes e o chão frágil com a caixa
        criar(f, 0, -4, 7, 11, 2);
        criar(f, 0, -4, 18, 18, 8);
        criar(f, TIPO_FRAGIL, 14, 18, 17, 1);
        colocarHumano(f, 2, 16);
        fabrica(f, 1, 5, 1, 5, 6, 1);      //uma patrulha por vez, a cada 6 segundos
        teleporte(f, 5, 5, 13, 5);
        criarInimigo(f, INIMIGO_CAIXA, 28, 17);
    }
}

//--------------------------------------------------
//  Fase 10: revisão das decisões
//--------------------------------------------------

static void fase10(Montagem* f, int tela) {

    if (tela == 1) {            //esteira, plataforma e laser: um programa para os três
        chao(f, 1, 8);
        chao(f, 27, 30);
        humanoNoChao(f);
        fundoMadeira(f, 2, 15, 3);
        esteira(f, 9, 18, 5, -1, 3);
        vaiEVem(f, 15, 18, 4, 15, 16)->sentido = ladoSorteado();
        laserDoTeto(f, 29, 4, true);
    }
    if (tela == 2) {            //carregador parado de costas, caixa em um botão, robô no outro
        chaoInteiro(f);
        poleiro(f);
        Platform* fogo = portaoFirewall(f, 25);
        botao(f, 16, 17, fogo);
        botao(f, 23, 17, fogo);
        morro(f, 21, 1, 1);
        inimigo(f, INIMIGO_CARREGADOR, 10, 16, -1)->parado = true;
        criarInimigo(f, INIMIGO_CAIXA, 11, 17);
    }
    if (tela == 3) {            //blindado, canhão, barreira e piso frágil
        chao(f, 1, 22);
        chao(f, 28, 30);
        poleiro(f);
        botao(f, 12, 17, portaoFirewall(f, 17));
        morro(f, 15, 1, 1);
        inimigo(f, INIMIGO_BLINDADO, 9, 16, 1);
        canhao(f, 19, 17, 6);
        portaoBarreira(f, 21);
        criar(f, TIPO_FRAGIL, 23, 18, 5, 1);
        criarInimigo(f, INIMIGO_CAIXA, 25, 17);
    }
}

//--------------------------------------------------
//  Fase 11: por e Esperar (e a porta temporizada)
//--------------------------------------------------

static void fase11(Montagem* f, int tela) {

    if (tela == 1) {            //22 quadrados de viagem: um Mover só não chega
        chao(f, 1, 3);
        chao(f, 29, 30);
        colocarHumano(f, 2, 16);
        movel(f, 4, 18, 3);
        laserDoTeto(f, 16, 4, true);
    }
    if (tela == 2) {            //duas portas mantidas abertas (POR com ESPERAR) e o robô preso no meio
        chaoInteiro(f);
        humanoNoChao(f);
        portaoTempo(f, 12);
        portaoTempo(f, 18);
        Platform* fogo = portaoFirewall(f, 26);
        botao(f, 22, 17, fogo);
        morro(f, 23, 1, 2);
    }
    if (tela == 3) {            //espere antes de o elevador subir
        chao(f, 1, 8);
        chao(f, 16, 30);
        movel(f, 12, 18, 4);
        criar(f, 0, 16, 10, 15, 8);
        ponte(f, 9, 18, 3)->programavel = false;
        humanoNoChao(f);
        laserDoTeto(f, 26, 4, true);
    }
}

//--------------------------------------------------
//  Fase 12: sincronia
//--------------------------------------------------

static void fase12(Montagem* f, int tela) {

    if (tela == 1) {            //caminho em L
        chao(f, 1, 8);
        chao(f, 24, 30);
        criar(f, 0, 24, 11, 7, 7);
        criar(f, 0, 15, 1, 2, 7);       //teto: subir demais não adianta
        movel(f, 9, 18, 4);
        humanoNoChao(f);
        laserDoTeto(f, 28, 4, true);
    }
    if (tela == 2) {            //atravesse a porta antes que ela feche
        chaoInteiro(f);
        humanoNoChao(f);
        portaoTempo(f, 12);
        Platform* fogo = portaoFirewall(f, 24);
        botao(f, 19, 17, fogo);
        morro(f, 20, 1, 1);
        fundoMadeira(f, 26, 15, 3);
    }
    if (tela == 3) {            //o carregador leva a caixa e a plataforma aperta o botão alto
        chaoInteiro(f);
        poleiro(f);
        Platform* fogo = portaoFirewall(f, 25);
        botao(f, 18, 17, fogo);
        botao(f, 22, 12, fogo);
        movel(f, 22, 16, 2);
        inimigo(f, INIMIGO_CARREGADOR, 13, 16, 1)->parado = true;
        criarInimigo(f, INIMIGO_CAIXA, 14, 17);
        mola(f, 27, 18);
        morro(f, 28, 3, 4);
    }
}

//--------------------------------------------------
//  Fase 13: enquanto, não e Descarregar. Valores sorteados: o programa precisa servir para todos
//--------------------------------------------------

static void fase13(Montagem* f, int tela) {

    if (tela == 1) {            //três geradores com cargas diferentes
        chaoInteiro(f);
        humanoNoChao(f);
        int carga[3] = { sorteio(2, 5), 0, 0 };
        do carga[1] = sorteio(2, 5); while (carga[1] == carga[0]);
        do carga[2] = sorteio(2, 5); while (carga[2] == carga[0] || carga[2] == carga[1]);
        gerador(f, 8, 17, carga[0], portaoBarreira(f, 11));
        gerador(f, 15, 17, carga[1], portaoBarreira(f, 18));
        fundoMadeira(f, 19, 15, 2);
        gerador(f, 22, 17, carga[2], portaoBarreira(f, 25));
    }
    if (tela == 2) {            //dois elevadores: sobem até encostar no botão, que muda de altura
        chaoInteiro(f);
        humanoNoChao(f);
        int alto1 = sorteio(11, 13);
        int alto2 = alto1 - sorteio(2, 4);
        movel(f, 8, 17, 3);
        botao(f, 8, alto1, 0);              //o elevador para quando encosta no botão
        madeira(f, 11, alto1, 6, 18);
        movel(f, 17, alto1, 3);
        botao(f, 17, alto2, 0);
        madeira(f, 20, alto2, 10, 18);
        morro(f, 30, 1, 18 - alto2);       //sem isso dava para passar por baixo da madeira
    }
    if (tela == 3) {            //o robô preso atravessa degraus que mudam de lugar
        chaoInteiro(f);
        humanoNoChao(f);
        int lugar[4] = { 12, 15, 18, 21 };
        int fora = sorteio(0, 3);       //um dos quatro lugares fica sem degrau
        for (int i = 0; i < 4; i++) {
            if (i != fora) morro(f, lugar[i] + sorteio(0, 1), 1, 1);
        }
        Platform* fogo = portaoFirewall(f, 28);
        botao(f, 25, 17, fogo);
        morro(f, 26, 1, 2);
    }
}

//--------------------------------------------------
//  Fase 14: qual laço usar? (eletroímã)
//--------------------------------------------------

static void fase14(Montagem* f, int tela) {

    if (tela == 1) {            //o ímã viaja pendurado na plataforma até o botão
        chaoInteiro(f);
        humanoNoChao(f);
        int coluna = sorteio(17, 20);
        Platform* fogo = portaoFirewall(f, 24);
        movel(f, 10, 11, 3);
        ima(f, 10, 12);
        criarInimigo(f, INIMIGO_CAIXA, 10, 17);
        botao(f, coluna, 17, fogo);
        botao(f, coluna + 2, 11, 0);        //marca no trilho: a plataforma sente que chegou
        criar(f, 0, 9, 10, 15, 1);          //trilho
        mola(f, 26, 18);
        morro(f, 27, 4, 4);
    }
    if (tela == 2) {            //o robô preso anda até achar o botão
        chaoInteiro(f);
        humanoNoChao(f);
        int coluna = sorteio(16, 20);
        botao(f, coluna, 17, portaoFirewall(f, 12));
        morro(f, coluna + 1, 1, 1);
        parede(f, 26);
        teleporte(f, 24, 16, 28, 16);
    }
    if (tela == 3) {            //ímã e dois geradores: um programa para os três
        chaoInteiro(f);
        poleiro(f);
        Platform* m = ima(f, 14, 13);
        m->ligado = true;
        botao(f, 14, 17, portaoFirewall(f, 19));
        criarInimigo(f, INIMIGO_CAIXA, 14, 14);
        int carga1 = sorteio(2, 5);
        int carga2 = carga1 == 5 ? sorteio(2, 4) : carga1 + 1;
        gerador(f, 22, 17, carga1, portaoBarreira(f, 24));
        gerador(f, 26, 17, carga2, portaoBarreira(f, 28));
    }
}

//--------------------------------------------------
//  Fase 15: operação final
//--------------------------------------------------

static void fase15(Montagem* f, int tela) {

    if (tela == 1) {            //invasão: lasers sorteados, porta temporizada e sentinela
        chaoInteiro(f);
        humanoNoChao(f);
        laserDoTeto(f, 9, 4, true);
        laserDoTeto(f, 14, 4, rand() % 2 == 0);
        portaoTempo(f, 20);
        morro(f, 24, 1, 1);
        inimigo(f, INIMIGO_SENTINELA, 29, 16, -1);
        bloqueio(f, 25, 9, 6, 5);           //de cima ninguém programa a sentinela
    }
    if (tela == 2) {            //sabotagem: ímã na plataforma, um robô no botão e o canhão
        chaoInteiro(f);
        poleiro(f);
        Platform* fogo = portaoFirewall(f, 23);
        movel(f, 9, 12, 2);
        ima(f, 9, 13);
        criarInimigo(f, INIMIGO_CAIXA, 9, 17);
        botao(f, 14, 17, fogo);
        morro(f, 15, 1, 1);
        botao(f, 19, 17, fogo);
        travado(canhao(f, 21, 17, 6));      //este canhão não aceita programa
        canhao(f, 25, 17, 6);
        portaoBarreira(f, 28);
    }
    if (tela == 3) {            //núcleo: geradores sorteados apagam barreiras e o laser
        poleiro(f);
        chaoInteiro(f);
        int carga[3] = { sorteio(2, 5), sorteio(2, 5), sorteio(2, 5) };
        gerador(f, 9, 17, carga[0], portaoBarreira(f, 12));
        gerador(f, 14, 17, carga[1], portaoBarreira(f, 18));
        Platform* l = laserDoTeto(f, 21, 4, true);
        gerador(f, 19, 17, carga[2], l);    //este gerador alimenta o laser
        morro(f, 27, 4, 4);
        inimigo(f, INIMIGO_PATRULHA, 23, 17, 1);
        fundoMadeira(f, 2, 15, 2);
    }
}

//--------------------------------------------------
//  Robô de serviço
//--------------------------------------------------

bool faseRoboPreso(int fase, int tela, int* x, int* y) {

    *y = 540;       //em pé no chão

    if (fase == 4 && tela == 2) { *x = 576; *y = 216; return true; }   //em cima da madeira (coluna 17)
    if (fase == 5 && tela == 2) { *x = 612; *y = 216; return true; }   //em cima da plataforma (coluna 18)
    if (fase == 7 && tela == 1) { *x = 324; *y = 468; return true; }   //no chão (coluna 10)
    if (fase == 7 && tela == 2) { *x = 828; *y = 144; return true; }   //em cima da terra, antes do botão 1 (coluna 24)
    if (fase == 9 && tela == 1) { *x = 72; *y = 72; return true; }     //lá em cima, ao lado do botão (coluna 3)
    if (fase == 9 && tela == 2) { *x = 180; return true; }     //no chão (coluna 6)
    if (fase == 11 && tela == 2) { *x = 324; return true; }    //antes das duas portas
    if (fase == 13 && tela == 3) { *x = 324; return true; }
    if (fase == 14 && tela == 2) { *x = 468; return true; }

    return false;
}

//Robô que já começa em uso numa tela sem plataforma de nascimento (o "\\" do fases.txt)
bool faseRoboEmUso(int fase, int tela, int* x, int* y) {

    if (fase == 6 && tela == 2) { *x = 432; *y = 252; return true; }     //em cima da madeira (coluna 13)

    return false;
}

//--------------------------------------------------
//  Montagem
//--------------------------------------------------

//Placa de fim na saída da tela 3: em cima do chão mais alto da última coluna
static void placaDeFim(Montagem* f) {

    for (int i = 0; i < f->c->quantasPlataformas; i++) {
        if (f->c->plataformas[i]->tipo == TIPO_PLACA) return;      //já tem uma placa posta à mão
    }

    int melhor = -1;

    for (int i = 0; i < f->c->quantasPlataformas; i++) {
        Platform* p = f->c->plataformas[i];
        if (p->tipo != 0 && p->tipo != TIPO_MADEIRA) continue;
        if (p->x > 1044 || p->x + p->largura < 1080) continue;

        //em cima precisa estar livre
        bool livre = true;
        for (int j = 0; j < f->c->quantasPlataformas && livre; j++) {
            Platform* o = f->c->plataformas[j];
            if (o != p && (o->tipo == 0 || o->tipo == TIPO_MADEIRA) && o->x < 1080 && o->x + o->largura > 1044 &&
                o->y < p->y && o->y + o->altura > p->y - 36) livre = false;
        }
        if (livre && (melhor < 0 || p->y < melhor)) melhor = p->y;
    }

    if (melhor > 0) criar(f, TIPO_PLACA, 30, melhor / 36, 1, 1);
}

void faseMontar(Cenario* c, int fase, int tela, Game* jogo, Platform* nascimento, Platform objetos[], Enemie extras[]) {

    static void (*const fases[QUANTAS_FASES])(Montagem*, int) = {
        fase1, fase2, fase3, fase4, fase5, fase6, fase7, fase8,
        fase9, fase10, fase11, fase12, fase13, fase14, fase15
    };

    Montagem f = { c, jogo, objetos, extras, 0, 0 };

    nascimento->tipo = 4;
    platform(&jogo->width, &jogo->height, 1, 17, 1, 1, nascimento, jogo->bitmapBlocos);

    if (fase < 1 || fase > QUANTAS_FASES) fase = 1;
    fases[fase - 1](&f, tela);

    if (f.nascimentoColuna > 0) {
        platform(&jogo->width, &jogo->height, f.nascimentoColuna, f.nascimentoLinha, 1, 1, nascimento, jogo->bitmapBlocos);
    }

    if (tela == TELAS_POR_FASE) placaDeFim(&f);

    if (f.semNascimento == false) cenarioPlataforma(c, nascimento);   //depois do chão, na ordem das colisões
    else nascimento->largura = 0;       //avisa o Stages.c: a tela começa com o humano
}

//--------------------------------------------------
//  Dicas: ficam no menu de programação (tecla E)
//--------------------------------------------------

const char* faseDica(int fase, int tela, int linha) {

    static const char* const dicas[QUANTAS_FASES][TELAS_POR_FASE][2] = {
        { { "Transforme a patrulha perto do morro e suba nela.", "Faça o mesmo com a segunda patrulha para chegar lá no alto." },
          { "Desça e espere a patrulha passar embaixo do teto.", "Transforme-a perto do morro e use-a como degrau." },
          { "Transforme cada drone quando ele estiver no lugar certo.", "Os drones viram degraus até a madeira lá no alto." } },
        { { "Mover para a frente leva a plataforma para o lado da seta.", "Leve a plataforma até perto do bloco de terra antes de pular." },
          { "A plataforma de cima pode descer: Mover para baixo.", "Em cima dela: para a frente até o paredão e depois para cima." },
          { "Desça e transforme a patrulha perto da madeira.", "Do bloco, suba de madeira em madeira." } },
        { { "Um programa pode ter vários comandos: subir e ir para a direita.", "Suba na plataforma antes de programar." },
          { "Leve a plataforma para baixo da madeira e desça nela.", "Passe por baixo do U, suba e passe por cima dos espinhos." },
          { "O canhão aponta para cima. Quantas vezes girar até a barreira?", "Depois, a plataforma leva você e o canhão até o fim." } },
        { { "O robô sobe com a plataforma e fica no botão (T).", "Com o fogo apagado, passe por baixo com o humano (Q)." },
          { "Programe o robô preso: Andar até o botão.", "Gire o canhão para a barreira e leve a plataforma até o fim." },
          { "Deixe o robô perto do paredão (T).", "Transforme o robô em bloco e use-o como degrau." } },
        { { "Suba na plataforma e programe: Mover para cima.", "Lá em cima, pule para a madeira." },
          { "Fique no botão para apagar o fogo e programe o robô preso.", "Com o robô no botão, pule para a plataforma e leve-a até o fim." },
          { "Transforme a patrulha e deixe o robô na ponta direita da plataforma.", "Transforme o robô, suba com a plataforma e use-o como degrau." } },
        { { "Os espelhos jogam o laser para baixo. Girar troca o lado.", "Gire cada espelho antes de passar embaixo dele." },
          { "O robô já começa em cima da madeira: pule até o botão.", "Com o robô no botão (T), o fogo apaga e o humano passa por baixo." },
          { "O carregador está desligado. O drone pode apertar o botão.", "Encostado na caixa ele para; por cima do carregador ele passa." } },
        { { "A saída agora fica lá embaixo, à direita.", "Pule do fim do chão para o chão de baixo." },
          { "O robô preso no botão 1 levanta a ponte, e o blindado passa.", "Lá embaixo, faça o blindado Parar em cima dos dois botões." },
          { "Os três receptores juntos apagam o fogo.", "Gire os espelhos para levar os raios até eles." } },
        { { "Ligue o ventilador e o ímã: a caixa sobe e gruda nele.", "Leve a caixa até o botão: a ponte abaixa." },
          { "Os três botões abrem a porta, mas só juntos.", "Leve cada drone até um botão e transforme-o lá." },
          { "Os ímãs puxam o robô: ele anda pendurado neles.", "Deixe o robô no botão lá no alto: a ponte cobre o buraco." } },
        { { "Programe o robô lá em cima: no botão, ele abre a porta.", "Pule na mola e vá para a direita." },
          { "Programe o robô preso para segurar o botão 1: a porta abre.", "Suba na madeira pela mola e pule para a direita." },
          { "A caixa e as patrulhas pesam no piso frágil.", "Transforme a patrulha e atravesse pulando." } },
        { { "Um programa só para esteira, plataforma e laser. Máximo 6 blocos.", "SE ligado: Desativar. SENÃO: acerte o lado e mande a plataforma." },
          { "O carregador está de costas. Caixa em um botão, robô no outro.", "O mesmo programa serve para os dois tiros no carregador." },
          { "Blindado, canhão, barreira e um piso que não aguenta peso demais.", "Planeje antes de gastar cargas." } },
        { { "A viagem tem 22 quadrados e um Mover só anda 10. Máximo 2 blocos.", "POR repete o que está dentro: quantas vezes? Antes, desligue o laser." },
          { "Duas portas: o robô preso precisa passar pelas duas até o botão.", "POR com ESPERAR dentro mantém cada porta aberta por mais tempo." },
          { "ESPERAR dá tempo de você chegar ao elevador.", "Depois, POR sobe o elevador quadrado por quadrado. Lá em cima, um laser." } },
        { { "O caminho é em L: junte os passos em uma fila.", "Lá no alto, um laser." },
          { "A porta fica aberta por 3 segundos.", "Programe o robô e a porta na hora certa." },
          { "O carregador leva a caixa; a plataforma aperta o botão alto.", "A mola leva até a saída." } },
        { { "As cargas dos geradores são sorteadas: veja as luzes.", "Um programa só, de 2 blocos, para os três: ENQUANTO tiver bateria..." },
          { "A altura dos botões muda a cada tentativa.", "Um programa só para os dois elevadores: suba ENQUANTO NÃO encostar no botão." },
          { "Os degraus mudam de lugar. O robô preso vai sozinho até o botão.", "ENQUANTO NÃO estiver no botão: SE livre, andar; SENÃO, pular." } },
        { { "Ligue o ímã, leve a plataforma até a marca e desligue o ímã.", "A marca muda de lugar: ENQUANTO NÃO encostar nela, ande." },
          { "O botão muda de lugar. O robô preso precisa parar em cima dele.", "Qual laço usar: POR ou ENQUANTO?" },
          { "Um programa só para o ímã e os dois geradores. Máximo 4 blocos.", "Esvazie as baterias e solte a caixa." } },
        { { "Invasão: lasers sorteados, porta temporizada e sentinela.", "Sem dicas daqui em diante." },
          { "Sabotagem.", "" },
          { "Núcleo.", "" } }
    };

    if (fase < 1 || fase > QUANTAS_FASES || tela < 1 || tela > TELAS_POR_FASE) return "";
    return dicas[fase - 1][tela - 1][linha];
}
