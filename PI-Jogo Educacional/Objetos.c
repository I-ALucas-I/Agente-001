#include "Objetos.h"
#include "Collision.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <string.h>
#include <math.h>

#define LARGURA_TELA 1080
#define ALTURA_TELA 720
#define QUADRADO 36

//--------------------------------------------------
//  Montagem
//--------------------------------------------------

void cenarioIniciar(Cenario* c, Player p[], int quantosPlayers, int* pa) {
    memset(c, 0, sizeof(*c));
    c->jogador = p;
    c->quantosPlayers = quantosPlayers;
    c->pa = pa;
}

void cenarioPlataforma(Cenario* c, Platform* pl) {
    if (c->quantasPlataformas < MAX_PLATAFORMAS) c->plataformas[c->quantasPlataformas++] = pl;
}

void cenarioInimigo(Cenario* c, Enemie* e) {
    if (c->quantosInimigos < MAX_INIMIGOS) c->inimigos[c->quantosInimigos++] = e;
}

//--------------------------------------------------
//  Perguntas sobre o cenário
//--------------------------------------------------

bool retangulosSeTocam(int x1, int y1, int l1, int a1, int x2, int y2, int l2, int a2) {
    return x1 < x2 + l2 && x1 + l1 > x2 && y1 < y2 + a2 && y1 + a1 > y2;
}

//O retângulo passaria a encostar neste outro se andasse (dx, dy)?
//O que já estava encostado por dentro (como as pernas das plataformas) não conta
static bool passariaAEncostar(int x, int y, int largura, int altura, int dx, int dy, int ox, int oy, int ol, int oa) {
    return retangulosSeTocam(x, y, largura, altura, ox, oy, ol, oa) == false &&
        retangulosSeTocam(x + dx, y + dy, largura, altura, ox, oy, ol, oa);
}

//As chamas ligadas seguram os inimigos (menos o blindado). Corpos passam, mas morrem
static bool chamasBarram(Cenario* c, Enemie* e, int x, int y, int largura, int altura, int dx, int dy) {

    if (e->tipo == INIMIGO_BLINDADO) return false;

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* f = c->plataformas[i];

        if (f->tipo != TIPO_FIREWALL || f->aberto == true) continue;

        int fx, fy, fl, fa;
        firewallChamas(f, &fx, &fy, &fl, &fa);

        if (passariaAEncostar(x, y, largura, altura, dx, dy, fx, fy, fl, fa)) return true;
    }

    return false;
}

//Pode andar (dx, dy) sem entrar em nada sólido?
//Sólido = plataforma com solid == 0, corpo em bloco e inimigo em bloco
bool cenarioPodeIr(Cenario* c, int x, int y, int largura, int altura, int dx, int dy, Platform* ignorarP, Enemie* ignorarE) {

    if (dx < 0 && x + dx < 0) return false;
    if (dx > 0 && x + dx + largura > LARGURA_TELA) return false;
    if (dy < 0 && y + dy < 0) return false;
    if (dy > 0 && y + dy + altura > ALTURA_TELA) return false;

    //ignorarE é o inimigo que está andando (vazio quando é um corpo ou plataforma)
    if (ignorarE != 0 && chamasBarram(c, ignorarE, x, y, largura, altura, dx, dy)) return false;

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* s = c->plataformas[i];

        if (s == ignorarP || s->solid != 0) continue;

        if (s->tipo == TIPO_MADEIRA) {      //só segura quem desce sobre o topo
            if (dy > 0 && y + altura <= s->y && y + altura + dy > s->y && x + largura > s->x && x < s->x + s->largura) return false;
            continue;
        }

        if (passariaAEncostar(x, y, largura, altura, dx, dy, s->x, s->y, s->largura, s->altura)) return false;
    }

    for (int i = 0; i < c->quantosPlayers; i++) {
        Player* p = &c->jogador[i];

        if (p->active && p->virouBloco && p->carregado == false &&
            passariaAEncostar(x, y, largura, altura, dx, dy, p->x, p->y, p->largura, p->altura * 2)) return false;
    }

    for (int i = 0; i < c->quantosInimigos; i++) {
        Enemie* e = c->inimigos[i];

        if (e != ignorarE && e->mudar != 0 && passariaAEncostar(x, y, largura, altura, dx, dy, e->x, e->y, e->largura, e->altura)) return false;
    }

    return true;
}

//Há espaço um quadrado à frente? (sensor "caminho livre")
bool caminhoLivre(Cenario* c, int x, int y, int largura, int altura, int dirX, int dirY, Platform* ignorarP, Enemie* ignorarE) {

    if (dirX == 0 && dirY == 0) dirX = 1;

    return cenarioPodeIr(c, x, y, largura, altura, dirX * QUADRADO, dirY * QUADRADO, ignorarP, ignorarE);
}

bool cenarioSobreBotao(Cenario* c, int x, int y, int largura, int altura) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* b = c->plataformas[i];

        if (b->tipo == TIPO_BOTAO && retangulosSeTocam(x, y, largura, altura, b->x, b->y, b->largura, b->altura)) return true;
    }

    return false;
}

//--------------------------------------------------
//  "Coisas": corpos e inimigos tratados do mesmo jeito
//  pelos objetos (esteira, mola, ventilador, ímã...)
//--------------------------------------------------

typedef struct {

    int* x;
    int* y;
    int largura;
    int altura;
    float* velY;
    Player* p;      // um dos dois é 0
    Enemie* e;

} Coisa;

#define MAX_COISAS (8 + MAX_INIMIGOS)

//Quem está sendo carregado fica de fora
static int listarCoisas(Cenario* c, Coisa lista[]) {
    int n = 0;

    for (int i = 0; i < c->quantosPlayers && n < MAX_COISAS; i++) {
        Player* p = &c->jogador[i];
        if (p->active == false || p->carregado) continue;

        Coisa k = { &p->x, &p->y, p->largura, p->altura * 2, &p->velY, p, 0 };
        lista[n++] = k;
    }

    for (int i = 0; i < c->quantosInimigos && n < MAX_COISAS; i++) {
        Enemie* e = c->inimigos[i];
        if (e->carregado) continue;

        Coisa k = { &e->x, &e->y, e->largura, e->altura, &e->velY, 0, e };
        lista[n++] = k;
    }

    return n;
}

static bool coisaEmBloco(Coisa* k) {
    return k->p != 0 ? k->p->virouBloco : k->e->mudar != 0;
}

static bool coisaVoa(Coisa* k) {
    return k->e != 0 && k->e->tipo == INIMIGO_DRONE;
}

//Blindado pesa 3, carregador 2, o resto 1
static int coisaPeso(Coisa* k) {
    if (k->e != 0 && k->e->tipo == INIMIGO_BLINDADO) return 3;
    if (k->e != 0 && k->e->tipo == INIMIGO_CARREGADOR) {
        return 2 + (k->e->cargaPlayer != 0 || k->e->cargaInimigo != 0);
    }
    return 1;
}

static void coisaSaiuDoChao(Coisa* k) {
    if (k->p != 0) k->p->standing = false;
    else k->e->noChao = false;
}

static bool coisaEm(Coisa* k, int x, int y, int largura, int altura) {
    return retangulosSeTocam(*k->x, *k->y, k->largura, k->altura, x, y, largura, altura);
}

//Está em pé em cima da plataforma?
static bool emCima(int x, int y, int largura, int altura, Platform* pl) {
    int baixo = y + altura;
    return x + largura > pl->x && x < pl->x + pl->largura && baixo >= pl->y - 2 && baixo <= pl->y + 2;
}

//Empurra 1 pixel de cada vez e para antes de entrar em algo.
//Assim as forças (esteira, vento, ímã) não colocam ninguém dentro da parede
static void empurrar(Cenario* c, Coisa* k, int dx, int dy) {
    int passosX = dx < 0 ? -dx : dx;
    int passosY = dy < 0 ? -dy : dy;
    int sx = dx > 0 ? 1 : -1;
    int sy = dy > 0 ? 1 : -1;

    for (int i = 0; i < passosX; i++) {
        if (cenarioPodeIr(c, *k->x, *k->y, k->largura, k->altura, sx, 0, 0, k->e) == false) break;
        *k->x += sx;
    }
    for (int i = 0; i < passosY; i++) {
        if (cenarioPodeIr(c, *k->x, *k->y, k->largura, k->altura, 0, sy, 0, k->e) == false) break;
        *k->y += sy;
    }
}

//Mata um corpo (laser, bala). Bloco, protegido e carregado não morrem
static void acertarCorpo(Cenario* c, int i) {
    playerMorrer(c->jogador, c->quantosPlayers, i, c->pa);
}

//--------------------------------------------------
//  Movimento das plataformas
//--------------------------------------------------

//Objeto apoiado em cima da plataforma ou pendurado embaixo dela
static bool objetoVaiJunto(Platform* o, Platform* pl) {

    bool leva = o->tipo == TIPO_CANHAO || o->tipo == TIPO_VENTILADOR || o->tipo == TIPO_LASER || o->tipo == TIPO_ESPELHO ||
        o->tipo == TIPO_IMA || o->tipo == TIPO_GERADOR || o->tipo == TIPO_MOLA || o->tipo == TIPO_ESPINHO;

    if (leva == false) return false;
    if (o->x + o->largura <= pl->x || o->x >= pl->x + pl->largura) return false;

    int baixo = o->y + o->altura;
    return (baixo >= pl->y - 2 && baixo <= pl->y + 2) || (o->y >= pl->y + pl->altura - 2 && o->y <= pl->y + pl->altura + 2);
}

//Anda um passo, levando quem está em cima. false = algo no caminho
static bool platformAndar(Cenario* c, Platform* pl, int dx, int dy) {

    if (pl->x + dx < 0 || pl->x + dx + pl->largura > LARGURA_TELA || pl->y + dy < 0 || pl->y + dy + pl->altura > ALTURA_TELA) return false;

    Coisa coisas[MAX_COISAS];
    int n = listarCoisas(c, coisas);
    bool passageiro[MAX_COISAS];

    for (int i = 0; i < n; i++) {
        passageiro[i] = emCima(*coisas[i].x, *coisas[i].y, coisas[i].largura, coisas[i].altura, pl);
    }

    //Outras plataformas
    if (pl->solid == 0) {
        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* o = c->plataformas[i];

            if (o != pl && o->solid == 0 && o->tipo != TIPO_MADEIRA && objetoVaiJunto(o, pl) == false &&
                passariaAEncostar(pl->x, pl->y, pl->largura, pl->altura, dx, dy, o->x, o->y, o->largura, o->altura)) return false;
        }
    }

    for (int i = 0; i < n; i++) {
        Coisa* k = &coisas[i];

        if (passageiro[i] == true) {
            //subindo com alguém em cima que bateria no teto
            if (dy < 0 && cenarioPodeIr(c, *k->x, *k->y, k->largura, k->altura, 0, dy, pl, k->e) == false) return false;
        }
        else if (pl->solid == 0 && passariaAEncostar(pl->x, pl->y, pl->largura, pl->altura, dx, dy, *k->x, *k->y, k->largura, k->altura)) {
            return false;   //quem está no caminho segura a plataforma
        }
    }

    //Leva junto quem está em cima (quem bateria em uma parede fica para trás)
    for (int i = 0; i < n; i++) {
        Coisa* k = &coisas[i];

        if (passageiro[i] && cenarioPodeIr(c, *k->x, *k->y, k->largura, k->altura, dx, dy, pl, k->e)) {
            *k->x += dx;
            *k->y += dy;
        }
    }

    //Objetos em cima ou pendurados embaixo (canhão, ventilador, ímã...) andam junto
    if (pl->tipo == TIPO_MOVEL) {
        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* o = c->plataformas[i];

            if (o != pl && objetoVaiJunto(o, pl)) {
                o->x += dx;
                o->y += dy;
                o->andouX += dx;
            }
        }
    }

    pl->x += dx;
    pl->y += dy;
    pl->andouX += dx;
    return true;
}

//A ponte não anda: ela muda de largura. movX igual ao lado dela = esticar
//Tamanho da ponte na direção em que ela cresce (deitada: largura; em pé: altura)
static int ponteTamanho(Platform* pl) {
    return pl->ladoPonteY != 0 ? pl->altura : pl->largura;
}

//Ponte em pé: cresce na altura, para baixo ou para cima
static bool ponteCrescerEmPe(Cenario* c, Platform* pl, int cresce) {

    int nova = pl->altura + cresce;

    if (nova < QUADRADO || nova > pl->larguraMaxima) return false;

    if (cresce > 0) {
        int y = pl->ladoPonteY > 0 ? pl->y + pl->altura : pl->y - cresce;

        if (y < 0 || y + cresce > ALTURA_TELA) return false;

        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* o = c->plataformas[i];
            if (o != pl && o->solid == 0 && o->tipo != TIPO_MADEIRA && retangulosSeTocam(pl->x, y, pl->largura, cresce, o->x, o->y, o->largura, o->altura)) return false;
        }

        Coisa coisas[MAX_COISAS];
        int n = listarCoisas(c, coisas);

        for (int i = 0; i < n; i++) {
            if (coisaEm(&coisas[i], pl->x, y, pl->largura, cresce)) return false;
        }
    }

    if (pl->ladoPonteY < 0) pl->y -= cresce;
    pl->altura = nova;
    return true;
}

static bool ponteCrescer(Cenario* c, Platform* pl, int movX, int passo) {

    int cresce = movX == pl->ladoPonte ? passo : -passo;

    if (pl->ladoPonteY != 0) return ponteCrescerEmPe(c, pl, cresce);

    int nova = pl->largura + cresce;

    if (nova < QUADRADO || nova > pl->larguraMaxima) return false;

    if (cresce > 0) {
        //pedaço novo da ponte
        int x = pl->ladoPonte > 0 ? pl->x + pl->largura : pl->x - cresce;

        if (x < 0 || x + cresce > LARGURA_TELA) return false;

        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* o = c->plataformas[i];
            if (o != pl && o->solid == 0 && o->tipo != TIPO_MADEIRA && retangulosSeTocam(x, pl->y, cresce, pl->altura, o->x, o->y, o->largura, o->altura)) return false;
        }

        Coisa coisas[MAX_COISAS];
        int n = listarCoisas(c, coisas);

        for (int i = 0; i < n; i++) {
            if (coisaEm(&coisas[i], x, pl->y, cresce, pl->altura)) return false;
        }
    }

    if (pl->ladoPonte < 0) pl->x -= cresce;
    pl->largura = nova;
    return true;
}

//--------------------------------------------------
//  Balas
//--------------------------------------------------

static Bala* balaCriar(Cenario* c, float x, float y, float velX, float velY, Platform* canhao, Enemie* sentinela) {

    for (int i = 0; i < MAX_BALAS; i++) {
        Bala* b = &c->balas[i];

        if (b->ativa == false) {
            b->ativa = true;
            b->x = x;
            b->y = y;
            b->velX = velX;
            b->velY = velY;
            b->canhao = canhao;
            b->sentinela = sentinela;
            b->replica = false;
            return b;
        }
    }
    return 0;
}

//Oito direções, de 45 em 45 graus: 0 direita, 2 baixo, 4 esquerda, 6 cima
static void direcaoDoAngulo(int angulo, int* dx, int* dy) {
    static const int x[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
    static const int y[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

    *dx = x[angulo & 7];
    *dy = y[angulo & 7];
}

static void canhaoAtirar(Cenario* c, Platform* pl) {
    int dx, dy;
    direcaoDoAngulo(pl->angulo, &dx, &dy);

    float tamanho = (dx != 0 && dy != 0) ? 0.707f : 1.0f;     //diagonal com a mesma velocidade

    //A bala nasce logo depois da beirada do canhão
    balaCriar(c, pl->x + pl->largura / 2 + dx * (pl->largura / 2 + 4),
        pl->y + pl->altura / 2 + dy * (pl->altura / 2 + 4),
        dx * 12 * tamanho, dy * 12 * tamanho, pl, 0);
}

//--------------------------------------------------
//  Programa das plataformas e objetos
//--------------------------------------------------

//Só a plataforma móvel anda. O que estiver apoiado nela (ou pendurado embaixo) vai junto
static bool aceitaMover(int tipo) {
    return tipo == TIPO_MOVEL;
}

//Posição usada pelo Inverter. Na ponte, a "posição" é a largura
static int posicaoX(Platform* pl) {
    return pl->tipo == TIPO_PONTE ? ponteTamanho(pl) * pl->ladoPonte : pl->x;
}

//Ventilador, laser, esteira, ímã, canhão, porta temporizada e ponte.
//false = o objeto não sabe fazer isso
static bool ativar(Cenario* c, Platform* pl, bool liga) {

    if (pl->tipo == TIPO_VENTILADOR || pl->tipo == TIPO_LASER || pl->tipo == TIPO_ESTEIRA || pl->tipo == TIPO_IMA ||
        pl->tipo == TIPO_FABRICA) {
        pl->ligado = liga;
        execucaoProximo(&pl->exec);
        return true;
    }
    if (pl->tipo == TIPO_CANHAO) {
        if (liga == true) canhaoAtirar(c, pl);     //cada Ativar dispara uma vez
        execucaoProximo(&pl->exec);
        return true;
    }
    if (pl->tipo == TIPO_PORTA_TEMPO) {
        if (liga == true) {
            pl->aberto = true;
            pl->tempo = TEMPO_PORTA;
        }
        else if (pl->aberto == true) pl->tempo = 1;     //fecha assim que a passagem ficar livre
        platformAtualizarSolid(pl);
        execucaoProximo(&pl->exec);
        return true;
    }
    if (pl->tipo == TIPO_PONTE) {       //Ativar estica tudo; Desativar recolhe
        int distancia = liga ? pl->larguraMaxima - ponteTamanho(pl) : ponteTamanho(pl) - QUADRADO;

        movimentoComecar(&pl->mov, liga ? pl->ladoPonte : -pl->ladoPonte, 0, distancia, posicaoX(pl), pl->y);
        pl->exec.emAcao = true;
        return true;
    }

    return false;
}

//O ventilador é fino (18 pixels): de lado, a área de colisão fica em pé.
//false = não há espaço para virar
static bool ventiladorGirar(Cenario* c, Platform* pl, int novoAngulo) {

    bool deLado = novoAngulo == 0 || novoAngulo == 4;
    int comprido = pl->largura > pl->altura ? pl->largura : pl->altura;

    int largura = deLado ? 18 : comprido;
    int altura = deLado ? comprido : 18;
    int x = pl->x + (pl->largura - largura) / 2;
    int y = pl->y + pl->altura - altura;        //o fundo não muda de lugar

    if (largura != pl->largura) {

        if (x < 0 || x + largura > LARGURA_TELA || y < 0) return false;

        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* o = c->plataformas[i];
            if (o != pl && o->solid == 0 && o->tipo != TIPO_MADEIRA && retangulosSeTocam(x, y, largura, altura, o->x, o->y, o->largura, o->altura)) return false;
        }

        Coisa coisas[MAX_COISAS];
        int n = listarCoisas(c, coisas);

        for (int i = 0; i < n; i++) {
            if (retangulosSeTocam(x, y, largura, altura, *coisas[i].x, *coisas[i].y, coisas[i].largura, coisas[i].altura)) return false;
        }

        pl->x = x;
        pl->y = y;
        pl->largura = largura;
        pl->altura = altura;
    }

    pl->angulo = novoAngulo;
    return true;
}

//Começa o comando. false = impossível para este objeto
static bool platformComando(Cenario* c, Platform* pl, Bloco* b) {

    if (b->comando == COMANDO_MOVER) {

        if (aceitaMover(pl->tipo) == false) return false;

        //Para a frente = para o lado da seta (sentido). Trocar de lado só com Inverter
        int movX = 0;
        int movY = 0;

        if (b->direcao == DIRECAO_FRENTE) movX = pl->sentido;
        else if (b->direcao == DIRECAO_CIMA) movY = -1;
        else if (b->direcao == DIRECAO_BAIXO) movY = 1;
        else return false;

        pl->vaiEVem = false;
        movimentoComecar(&pl->mov, movX, movY, b->valor * QUADRADO, posicaoX(pl), pl->y);
        pl->exec.emAcao = true;
        return true;
    }
    if (b->comando == COMANDO_PARAR) {

        pl->mov.restante = 0;
        pl->vaiEVem = false;
        if (pl->tipo == TIPO_ESTEIRA) pl->ligado = false;
        execucaoProximo(&pl->exec);
        return true;
    }
    if (b->comando == COMANDO_INVERTER) {

        if (pl->vaiEVem == true || pl->tipo == TIPO_ESTEIRA || pl->tipo == TIPO_MOVEL) {     //troca o lado da seta
            pl->sentido = -pl->sentido;
            execucaoProximo(&pl->exec);
            return true;
        }
        if (movimentoInverter(&pl->mov, posicaoX(pl), pl->y) == false) return false;

        pl->exec.emAcao = true;
        return true;
    }
    if (b->comando == COMANDO_GIRAR) {

        if (pl->tipo == TIPO_ESPELHO) pl->angulo = (pl->angulo + b->valor) % 2;
        else if (pl->tipo == TIPO_CANHAO) pl->angulo = (pl->angulo + b->valor) % 8;           //45 graus
        else if (pl->tipo == TIPO_LASER) pl->angulo = (pl->angulo + 2 * b->valor) % 8;    //90 graus
        else if (pl->tipo == TIPO_VENTILADOR) {
            if (ventiladorGirar(c, pl, (pl->angulo + 2 * b->valor) % 8) == false) return false;
        }
        else return false;

        execucaoProximo(&pl->exec);
        return true;
    }
    if (b->comando == COMANDO_ATIVAR) return ativar(c, pl, true);
    if (b->comando == COMANDO_DESATIVAR) return ativar(c, pl, false);

    if (b->comando == COMANDO_DESCARREGAR) {

        if ((pl->tipo != TIPO_GERADOR && pl->tipo != TIPO_FABRICA) || pl->bateria <= 0) return false;

        pl->bateria--;

        //Acabou a energia: a barreira some, ou o laser ligado a ele apaga
        if (pl->bateria == 0 && pl->ligacao != 0) {
            if (pl->ligacao->tipo == TIPO_LASER) pl->ligacao->ligado = false;
            else {
                pl->ligacao->destruido = true;
                platformAtualizarSolid(pl->ligacao);
            }
        }

        pl->exec.espera = TICKS_POR_SEGUNDO / 2;    //meio segundo antes do próximo bloco
        return true;
    }

    return false;
}

void platformCodigo(Platform* pl, Cenario* c, ALLEGRO_EVENT event) {

    if (event.type != ALLEGRO_EVENT_TIMER) return;

    if (pl->destruido == true) return;

    if (pl->programavel == true) {

        //Sensores usados pelo se e pelo enquanto

        bool andando = pl->vaiEVem || pl->mov.restante > 0;
        int dirX = 0;
        int dirY = 0;

        if (pl->vaiEVem == true) dirX = pl->sentido;
        else if (pl->mov.restante > 0) {
            dirX = pl->mov.movX;
            dirY = pl->mov.movY;
        }

        if (pl->tipo == TIPO_ESTEIRA && pl->ligado == true) {
            andando = true;
            dirX = pl->sentido;
        }

        bool livre = caminhoLivre(c, pl->x, pl->y, pl->largura, pl->altura,
            pl->vaiEVem ? pl->sentido : pl->mov.ultimoX, pl->vaiEVem ? 0 : pl->mov.ultimoY, pl, 0);

        bool sensores[SENSOR_TOTAL];
        sensoresPreencher(sensores, andando == false, dirX, dirY, false, false, livre);

        sensores[SENSOR_LIGADO] = pl->ligado || (pl->tipo == TIPO_PORTA_TEMPO && pl->aberto);
        sensores[SENSOR_TEM_BATERIA] = pl->bateria > 0;
        sensores[SENSOR_SOBRE_BOTAO] = cenarioSobreBotao(c, pl->x, pl->y, pl->largura, pl->altura);

        Bloco* b = execucaoPasso(&pl->exec, sensores);

        if (pl->exec.interrompeu == true) pl->mov.restante = 0;

        if (b != 0 && pl->exec.emAcao == false) {	//começando um comando

            if (platformComando(c, pl, b) == false) {
                execucaoAvisar(&pl->exec, AVISO_IMPOSSIVEL);
                execucaoProximo(&pl->exec);
            }
        }
        else if (b != 0 && pl->mov.restante <= 0) {
            execucaoProximo(&pl->exec);		// o comando terminou
        }
    }

    //Plataforma que vai e volta sozinha (2 pixels)

    if (pl->vaiEVem == true) {

        if (pl->x >= pl->limiteMax) pl->sentido = -1;
        if (pl->x <= pl->limiteMin) pl->sentido = 1;

        if (platformAndar(c, pl, 2 * pl->sentido, 0) == false) pl->sentido = -pl->sentido;
        return;
    }

    //Um passo do movimento (3 pixels)

    if (pl->mov.restante <= 0) return;

    int passo = pl->mov.restante < 3 ? pl->mov.restante : 3;
    bool andou;

    if (pl->tipo == TIPO_PONTE) andou = ponteCrescer(c, pl, pl->mov.movX, passo);
    else andou = platformAndar(c, pl, pl->mov.movX * passo, pl->mov.movY * passo);

    if (andou == false) pl->mov.restante = 0;      //bateu: o movimento acaba
    else pl->mov.restante -= passo;
}

//--------------------------------------------------
//  Carregador
//--------------------------------------------------

//Quem está sendo carregado fica em cima do carregador
static void posicionarCarga(Enemie* e) {

    if (e->cargaPlayer != 0) {
        e->cargaPlayer->x = e->x + (e->largura - e->cargaPlayer->largura) / 2;
        e->cargaPlayer->y = e->y - e->cargaPlayer->altura * 2;
        e->cargaPlayer->velY = 0;
    }
    if (e->cargaInimigo != 0) {
        e->cargaInimigo->x = e->x + (e->largura - e->cargaInimigo->largura) / 2;
        e->cargaInimigo->y = e->y - e->cargaInimigo->altura;
        e->cargaInimigo->velY = 0;
    }
}

//Pega uma caixa, uma patrulha ou um robô abandonado a até 1 quadrado de lado
bool cenarioCarregar(Cenario* c, Enemie* e) {

    if (e->tipo != INIMIGO_CARREGADOR || e->cargaPlayer != 0 || e->cargaInimigo != 0) return false;

    int x = e->x - QUADRADO;
    int y = e->y - 4;
    int largura = e->largura + 2 * QUADRADO;
    int altura = e->altura + 8;

    for (int i = 0; i < c->quantosInimigos; i++) {
        Enemie* o = c->inimigos[i];

        bool leve = o->tipo == INIMIGO_CAIXA || o->tipo == INIMIGO_PATRULHA;

        if (o != e && leve && o->mudar == 0 && o->carregado == false &&
            retangulosSeTocam(x, y, largura, altura, o->x, o->y, o->largura, o->altura)) {

            o->carregado = true;
            o->parado = true;
            o->exec.rodando = false;
            memset(&o->mov, 0, sizeof(o->mov));
            e->cargaInimigo = o;
            posicionarCarga(e);
            return true;
        }
    }

    //quantosPlayers - 1: o humano não pode ser carregado
    for (int i = 0; i < c->quantosPlayers - 1; i++) {
        Player* p = &c->jogador[i];

        if (p->active && p->inUse == false && p->virouBloco == false && p->carregado == false &&
            retangulosSeTocam(x, y, largura, altura, p->x, p->y, p->largura, p->altura * 2)) {

            p->carregado = true;
            p->exec.rodando = false;
            memset(&p->mov, 0, sizeof(p->mov));
            playerSoltarTeclas(p);
            e->cargaPlayer = p;
            posicionarCarga(e);
            return true;
        }
    }

    return false;
}

//Solta no chão, na frente. false = não está carregando ou não há espaço
bool cenarioSoltar(Cenario* c, Enemie* e) {

    if (e->cargaPlayer == 0 && e->cargaInimigo == 0) return false;

    int largura = e->cargaPlayer != 0 ? e->cargaPlayer->largura : e->cargaInimigo->largura;
    int altura = e->cargaPlayer != 0 ? e->cargaPlayer->altura * 2 : e->cargaInimigo->altura;

    int x = e->velocidade >= 0 ? e->x + e->largura + 1 : e->x - largura - 1;
    int y = e->y + e->altura - altura;

    if (x < 0 || x + largura > LARGURA_TELA) return false;

    //O espaço na frente precisa estar vazio
    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* s = c->plataformas[i];
        if (s->solid == 0 && retangulosSeTocam(x, y, largura, altura, s->x, s->y, s->largura, s->altura)) return false;
    }

    if (e->cargaPlayer != 0) {
        e->cargaPlayer->x = x;
        e->cargaPlayer->y = y;
    }
    else {
        e->cargaInimigo->x = x;
        e->cargaInimigo->y = y;
    }

    cenarioLargar(e);
    return true;
}

//Larga a carga onde ela está (ela cai com a gravidade)
void cenarioLargar(Enemie* e) {

    if (e->cargaPlayer != 0) {
        e->cargaPlayer->carregado = false;
        e->cargaPlayer->velY = 0;
        e->cargaPlayer = 0;
    }
    if (e->cargaInimigo != 0) {
        e->cargaInimigo->carregado = false;
        e->cargaInimigo->velY = 0;
        e->cargaInimigo = 0;
    }
}

//--------------------------------------------------
//  O que os objetos fazem sozinhos
//--------------------------------------------------

static bool alguemEm(Cenario* c, int x, int y, int largura, int altura) {
    Coisa coisas[MAX_COISAS];
    int n = listarCoisas(c, coisas);

    for (int i = 0; i < n; i++) {
        if (coisaEm(&coisas[i], x, y, largura, altura)) return true;
    }
    return false;
}

static void portasTemporizadas(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* pl = c->plataformas[i];

        if (pl->tipo == TIPO_PORTA_TEMPO && pl->aberto == true && pl->tempo > 0) {
            pl->tempo--;

            if (pl->tempo == 0) {
                if (alguemEm(c, pl->x, pl->y, pl->largura, pl->altura)) pl->tempo = 1;  //não fecha em cima de ninguém
                else {
                    pl->aberto = false;
                    platformAtualizarSolid(pl);
                }
            }
        }
    }
}

//Peso que o piso frágil está segurando: quem está em pé nele (com o meio do corpo
//sobre o piso) e quem está em pé em cima desses (uma caixa com um corpo em cima pesa 2).
//Quem está no ar, ao lado ou em outra plataforma não conta
static int pesoNoPiso(Coisa coisas[], int n, Platform* pl) {

    bool apoiado[MAX_COISAS] = { false };
    int peso = 0;

    for (int j = 0; j < n; j++) {
        Coisa* k = &coisas[j];
        int meio = *k->x + k->largura / 2;
        int baixo = *k->y + k->altura;

        if (coisaVoa(k) == false && *k->velY >= 0 && meio > pl->x && meio < pl->x + pl->largura && baixo >= pl->y - 2 && baixo <= pl->y + 2) {
            apoiado[j] = true;
            peso += coisaPeso(k);
        }
    }

    //Pilhas: até 3 andares
    for (int volta = 0; volta < 3; volta++) {
        for (int j = 0; j < n; j++) {
            Coisa* k = &coisas[j];
            if (apoiado[j] == true || coisaVoa(k) == true || *k->velY < 0) continue;

            for (int i = 0; i < n; i++) {
                Coisa* base = &coisas[i];
                if (apoiado[i] == false) continue;

                int baixo = *k->y + k->altura;
                if (*k->x + k->largura > *base->x && *k->x < *base->x + base->largura && baixo >= *base->y - 2 && baixo <= *base->y + 2) {
                    apoiado[j] = true;
                    peso += coisaPeso(k);
                    break;
                }
            }
        }
    }

    return peso;
}

//Esteira, mola e piso frágil agem em quem está em cima
static void efeitosDoChao(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* pl = c->plataformas[i];

        if (pl->destruido) continue;
        if (pl->tipo != TIPO_ESTEIRA && pl->tipo != TIPO_MOLA && pl->tipo != TIPO_FRAGIL) continue;

        Coisa coisas[MAX_COISAS];
        int n = listarCoisas(c, coisas);
        int peso = 0;

        for (int j = 0; j < n; j++) {
            Coisa* k = &coisas[j];

            if (coisaVoa(k) || *k->velY < 0 || emCima(*k->x, *k->y, k->largura, k->altura, pl) == false) continue;

            if (coisaEmBloco(k)) continue;

            if (pl->tipo == TIPO_ESTEIRA && pl->ligado) empurrar(c, k, 2 * pl->sentido, 0);

            if (pl->tipo == TIPO_MOLA) {
                *k->velY = -19;
                coisaSaiuDoChao(k);
            }
        }

        if (pl->tipo == TIPO_FRAGIL) {      //quebra depois de 1 segundo, no total, com peso 3 ou mais

            peso = pesoNoPiso(coisas, n, pl);

            if (peso >= 3) pl->tempo++;     //a rachadura não se conserta (pular não adianta)

            if (pl->tempo >= TICKS_POR_SEGUNDO) {
                pl->destruido = true;
                platformAtualizarSolid(pl);
            }
        }
    }
}

static void ventiladoresEImas(Cenario* c) {

    Coisa coisas[MAX_COISAS];
    int n = listarCoisas(c, coisas);

    for (int j = 0; j < n; j++) {
        Coisa* k = &coisas[j];

        if (coisaEmBloco(k)) continue;

        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* pl = c->plataformas[i];

            if (pl->ligado == false) continue;

            //Ventilador: alcance de 6 quadrados, só move quem pesa 1
            if (pl->tipo == TIPO_VENTILADOR && coisaPeso(k) == 1) {
                int alcance = 6 * QUADRADO;

                if (pl->angulo == 6 && coisaVoa(k) == false && coisaEm(k, pl->x, pl->y - alcance, pl->largura, alcance)) {
                    *k->velY -= 2.5f;
                    if (*k->velY < -5) *k->velY = -5;
                    coisaSaiuDoChao(k);
                }
                if (pl->angulo == 0 && coisaEm(k, pl->x + pl->largura, pl->y, alcance, pl->altura)) empurrar(c, k, 4, 0);
                if (pl->angulo == 4 && coisaEm(k, pl->x - alcance, pl->y, alcance, pl->altura)) empurrar(c, k, -4, 0);
            }

            //Ímã: puxa caixa, blindado e robô (o humano não) até 5 quadrados abaixo
            if (pl->tipo == TIPO_IMA) {
                bool metal = (k->e != 0 && (k->e->tipo == INIMIGO_CAIXA || k->e->tipo == INIMIGO_BLINDADO)) ||
                    (k->p != 0 && k->p != &c->jogador[c->quantosPlayers - 1]);

                if (metal && coisaEm(k, pl->x, pl->y + pl->altura, pl->largura, 5 * QUADRADO)) {
                    *k->velY = -1;          //anula a gravidade do próximo timer
                    coisaSaiuDoChao(k);
                    empurrar(c, k, pl->andouX, -4);
                }
            }
        }
    }
}

static void teleportes(Cenario* c) {

    Coisa coisas[MAX_COISAS];
    int n = listarCoisas(c, coisas);

    for (int j = 0; j < n; j++) {
        Coisa* k = &coisas[j];

        if (coisaEmBloco(k)) continue;

        bool* noTeleporte = k->p != 0 ? &k->p->noTeleporte : &k->e->noTeleporte;
        bool tocando = false;

        for (int i = 0; i < c->quantasPlataformas; i++) {
            Platform* t = c->plataformas[i];

            if (t->tipo != TIPO_TELEPORTE || coisaEm(k, t->x, t->y, t->largura, t->altura) == false) continue;

            tocando = true;
            int meio = *k->x + k->largura / 2;

            //Precisa sair do teleporte antes de usar de novo
            if (*noTeleporte == false && t->ligacao != 0 && meio > t->x && meio < t->x + t->largura) {
                *k->x = t->ligacao->x + (t->ligacao->largura - k->largura) / 2;
                *k->y = t->ligacao->y + t->ligacao->altura - k->altura;
                *noTeleporte = true;
                break;
            }
        }

        if (tocando == false) *noTeleporte = false;
    }
}

static bool pontoDentro(float px, float py, int x, int y, int largura, int altura) {
    return px > x && px < x + largura && py > y && py < y + altura;
}

static void laserPonto(Cenario* c, int indice, float x, float y) {
    if (c->laserPontos[indice] < MAX_PONTOS_LASER) {
        int n = c->laserPontos[indice]++;
        c->laserX[indice][n] = x;
        c->laserY[indice][n] = y;
    }
}

//Anda de 4 em 4 pixels até bater. "acertou" marca os receptores atingidos
static void lasers(Cenario* c, bool acertou[]) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* laser = c->plataformas[i];

        c->laserPontos[i] = 0;

        if (laser->tipo != TIPO_LASER || laser->ligado == false) continue;

        int dx, dy;
        direcaoDoAngulo(laser->angulo, &dx, &dy);

        float x = laser->x + laser->largura / 2;
        float y = laser->y + laser->altura / 2;
        Platform* ultimo = laser;      //não bate em si mesmo nem no último espelho
        int reflexoes = 0;
        bool bateu = false;

        laserPonto(c, i, x, y);

        for (int passo = 0; passo < 600 && bateu == false; passo++) {

            x += dx * 4;
            y += dy * 4;

            if (x < 0 || x > LARGURA_TELA || y < 0 || y > ALTURA_TELA) break;

            for (int j = 0; j < c->quantasPlataformas && bateu == false; j++) {
                Platform* o = c->plataformas[j];

                if (o == ultimo || o->destruido || pontoDentro(x, y, o->x, o->y, o->largura, o->altura) == false) continue;

                if (o->tipo == TIPO_ESPELHO) {
                    int cx = o->x + o->largura / 2;
                    int cy = o->y + o->altura / 2;

                    //reflete quando passa pelo centro
                    if (x < cx - 4 || x > cx + 4 || y < cy - 4 || y > cy + 4) continue;

                    int antesX = dx;
                    int antesY = dy;

                    if (o->angulo == 0) { dx = -antesY; dy = -antesX; }     //   /
                    else { dx = antesY; dy = antesX; }                      //   "\"

                    x = cx;
                    y = cy;
                    ultimo = o;

                    //laser preso entre espelhos
                    if (++reflexoes >= MAX_PONTOS_LASER - 1) bateu = true;
                    else laserPonto(c, i, x, y);
                }
                else if (o->tipo == TIPO_RECEPTOR && (o->angulo == 4 ? dx > 0 : dy > 0)) {      //só recebe pelo lado aberto (de cima; de lado: da esquerda)
                    acertou[j] = true;
                    bateu = true;
                }
                else if (o->solid == 0 && o->tipo != TIPO_MADEIRA) bateu = true;
            }

            for (int j = 0; j < c->quantosPlayers && bateu == false; j++) {
                Player* p = &c->jogador[j];

                if (p->active == false || p->carregado || pontoDentro(x, y, p->x, p->y, p->largura, p->altura * 2) == false) continue;

                if (p->virouBloco == false) acertarCorpo(c, j);
                bateu = true;
            }

            //inimigo em bloco segura o laser; os outros ele atravessa
            for (int j = 0; j < c->quantosInimigos && bateu == false; j++) {
                Enemie* e = c->inimigos[j];

                if (e->mudar != 0 && pontoDentro(x, y, e->x, e->y, e->largura, e->altura)) bateu = true;
            }
        }

        laserPonto(c, i, x, y);
    }
}

#define ESPERA_FIREWALL 45      // 1,5 segundo

//O botão (ou receptor) está ligado a este alvo? Vale o primeiro e as outras ligações
static bool botaoLigadoA(Platform* b, Platform* alvo) {

    if (b->tipo != TIPO_BOTAO && b->tipo != TIPO_RECEPTOR) return false;
    if (b->ligacao == alvo) return true;

    for (int i = 0; i < b->quantasLigacoes; i++) {
        if (b->outrasLigacoes[i] == alvo) return true;
    }
    return false;
}

//Botão apertado por corpo, inimigo, caixa ou plataforma em movimento. Receptor, só pelo laser.
//O firewall ligado a ele apaga enquanto TODOS os botões dele estiverem apertados.
//Um toque de passagem não basta: precisam ficar apertados por ESPERA_FIREWALL
static void botoes(Cenario* c, bool acertou[]) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* b = c->plataformas[i];

        if (b->tipo == TIPO_RECEPTOR) b->pressionado = acertou[i];     //só o laser aperta

        if (b->tipo != TIPO_BOTAO) continue;

        b->pressionado = alguemEm(c, b->x, b->y, b->largura, b->altura);

        for (int j = 0; j < c->quantasPlataformas; j++) {
            Platform* o = c->plataformas[j];

            //só as plataformas móveis
            if (o->tipo == TIPO_MOVEL &&
                retangulosSeTocam(o->x, o->y, o->largura, o->altura, b->x, b->y, b->largura, b->altura)) b->pressionado = true;
        }
    }

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* fogo = c->plataformas[i];

        if (fogo->tipo != TIPO_FIREWALL) continue;

        int total = 0;          //botões ligados a este firewall
        int apertados = 0;

        for (int j = 0; j < c->quantasPlataformas; j++) {
            Platform* b = c->plataformas[j];

            if (botaoLigadoA(b, fogo)) {
                total++;
                if (b->pressionado == true) apertados++;
            }
        }

        //fogo->tempo conta há quantos ticks todos os botões estão apertados
        if (total > 0 && apertados == total) {
            if (fogo->tempo < ESPERA_FIREWALL) fogo->tempo++;
        }
        else fogo->tempo = 0;

        fogo->aberto = fogo->tempo >= ESPERA_FIREWALL;     //aberto = apagado
        if (fogo->invertido == true) fogo->aberto = !fogo->aberto;     //o contrário: apertado = aceso
    }
}

//Porta temporizada ligada a botões: abre quando todos ficam apertados por 1,5 segundo e
//começa a fechar quando algum é solto (como o Desativar, não fecha em cima de ninguém).
//relogio conta há quantos ticks os botões dela estão apertados
static void portasPeloBotao(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* porta = c->plataformas[i];

        if (porta->tipo != TIPO_PORTA_TEMPO) continue;

        int total = 0;
        int apertados = 0;

        for (int j = 0; j < c->quantasPlataformas; j++) {
            Platform* b = c->plataformas[j];

            if (botaoLigadoA(b, porta)) {
                total++;
                if (b->pressionado == true) apertados++;
            }
        }

        if (total == 0) continue;      //porta sem botão: só abre com Ativar

        if (apertados == total) {
            if (porta->relogio < ESPERA_FIREWALL) porta->relogio++;

            if (porta->relogio >= ESPERA_FIREWALL) {
                porta->aberto = true;
                porta->tempo = TEMPO_PORTA;         //fica aberta enquanto estiver apertado
                platformAtualizarSolid(porta);
            }
        }
        else {
            if (porta->relogio >= ESPERA_FIREWALL && porta->aberto == true) porta->tempo = 1;     //soltou: fecha
            porta->relogio = 0;
        }
    }
}

//Ponte ligada a botões: estica quando todos ficam apertados por 1,5 segundo (e continua
//tentando enquanto estiverem, se algo estiver no caminho) e recolhe quando algum é solto.
//relogio conta há quantos ticks os botões dela estão apertados
static void pontesPeloBotao(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* ponte = c->plataformas[i];

        if (ponte->tipo != TIPO_PONTE) continue;

        int total = 0;
        int apertados = 0;

        for (int j = 0; j < c->quantasPlataformas; j++) {
            Platform* b = c->plataformas[j];

            if (botaoLigadoA(b, ponte)) {
                total++;
                if (b->pressionado == true) apertados++;
            }
        }

        if (total == 0) continue;      //ponte sem botão: só com Ativar e Desativar

        //Ponte invertida: começa esticada; os botões apertados por 1,5 segundo recolhem e soltar estica de novo
        if (ponte->invertido == true) {
            if (apertados == total) {
                if (ponte->relogio < ESPERA_FIREWALL) ponte->relogio++;
            }
            else ponte->relogio = 0;

            bool recolher = ponte->relogio >= ESPERA_FIREWALL;

            if (recolher && ponte->mov.restante <= 0 && ponteTamanho(ponte) > QUADRADO) {
                movimentoComecar(&ponte->mov, -ponte->ladoPonte, 0, ponteTamanho(ponte) - QUADRADO, posicaoX(ponte), ponte->y);
            }
            if (!recolher && ponte->mov.restante <= 0 && ponteTamanho(ponte) < ponte->larguraMaxima) {
                movimentoComecar(&ponte->mov, ponte->ladoPonte, 0, ponte->larguraMaxima - ponteTamanho(ponte), posicaoX(ponte), ponte->y);
            }
            continue;
        }

        if (apertados == total) {
            if (ponte->relogio < ESPERA_FIREWALL) ponte->relogio++;

            if (ponte->relogio >= ESPERA_FIREWALL && ponte->mov.restante <= 0 && ponteTamanho(ponte) < ponte->larguraMaxima) {
                movimentoComecar(&ponte->mov, ponte->ladoPonte, 0, ponte->larguraMaxima - ponteTamanho(ponte), posicaoX(ponte), ponte->y);
            }
        }
        else {
            if (ponte->relogio >= ESPERA_FIREWALL && ponteTamanho(ponte) > QUADRADO) {      //soltou: recolhe
                movimentoComecar(&ponte->mov, -ponte->ladoPonte, 0, ponteTamanho(ponte) - QUADRADO, posicaoX(ponte), ponte->y);
            }
            ponte->relogio = 0;
        }
    }
}

//A patrulha volta ao jogo como nova, na boca da fábrica, andando para o lado da boca
static void fabricaSoltar(Enemie* e, int x, int y, int lado) {

    e->x = x;
    e->y = y;
    e->velY = 0;
    e->velocidade = e->passo * lado;
    e->mudar = 0;
    e->parado = false;
    e->noChao = false;
    e->carregado = false;
    e->cargaPlayer = 0;
    e->cargaInimigo = 0;
    e->noTeleporte = false;
    memset(&e->mov, 0, sizeof(e->mov));
    execucaoReiniciar(&e->exec);
}

//Fábrica de inimigos: a cada "periodo" ticks, ligada e com bateria, gasta 1 de carga e solta
//pela boca uma patrulha dela que esteja fora da tela (na reserva ou caída num buraco).
//Se a boca estiver ocupada, espera ficar livre
static void fabricas(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* fb = c->plataformas[i];

        if (fb->tipo != TIPO_FABRICA || fb->destruido == true) continue;
        if (fb->ligado == false || fb->bateria <= 0) continue;

        if (fb->relogio < fb->periodo) {
            fb->relogio++;
            continue;
        }

        int x = fb->sentido > 0 ? fb->x + fb->largura - QUADRADO : fb->x;     //a boca, no fundo do bloco
        int y = fb->y + fb->altura - QUADRADO;

        if (alguemEm(c, x, y, QUADRADO, QUADRADO)) continue;

        for (int j = 0; j < c->quantosInimigos; j++) {
            Enemie* e = c->inimigos[j];

            if (e->origem == fb && e->y > ALTURA_TELA) {
                fabricaSoltar(e, x, y, fb->sentido);
                fb->bateria--;
                fb->relogio = 0;
                break;
            }
        }
    }
}

//Encostar nas chamas acesas mata o corpo (bloco e protegido não morrem). Inimigos não se ferem
static void chamas(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* fogo = c->plataformas[i];

        if (fogo->tipo != TIPO_FIREWALL || fogo->aberto == true) continue;

        int x, y, largura, altura;
        firewallChamas(fogo, &x, &y, &largura, &altura);

        for (int j = 0; j < c->quantosPlayers; j++) {
            Player* p = &c->jogador[j];

            if (p->active && p->carregado == false && retangulosSeTocam(p->x, p->y, p->largura, p->altura * 2, x, y, largura, altura)) {
                acertarCorpo(c, j);
            }
        }
    }
}

//Encostar nos espinhos mata o corpo. Bloco, protegido e carregado não morrem; inimigos também não.
//Os espinhos são sólidos: o retângulo cresce 1 pixel para contar quem só está encostado
static void espinhos(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* e = c->plataformas[i];

        if (e->tipo != TIPO_ESPINHO) continue;

        for (int j = 0; j < c->quantosPlayers; j++) {
            Player* p = &c->jogador[j];

            if (p->active && p->carregado == false &&
                retangulosSeTocam(p->x, p->y, p->largura, p->altura * 2, e->x - 1, e->y - 1, e->largura + 2, e->altura + 2)) {
                acertarCorpo(c, j);
            }
        }
    }
}

//O tiro da sentinela tem 8 x 8 pixels: colide pelo desenho, não só pelo centro
//(assim o muro baixo e a patrulha continuam no caminho com o braço mais alto)
static bool balaToca(Bala* b, int x, int y, int largura, int altura) {
    if (b->sentinela != 0) return retangulosSeTocam((int)b->x - 4, (int)b->y - 4, 8, 8, x, y, largura, altura);
    return pontoDentro(b->x, b->y, x, y, largura, altura);
}

//Tiro de código da sentinela replicadora: não mata nem destrói. Para em algo sólido ou numa área
//de interferência. Numa sentinela, ela vira replicadora também (reação em cadeia); em outro inimigo
//ou num robô abandonado, roda o código sem o Seguir. Atravessa o humano e o corpo em uso.
//true = o tiro acabou
static bool balaDeCodigo(Cenario* c, Bala* b) {

    for (int j = 0; j < c->quantasPlataformas; j++) {
        Platform* o = c->plataformas[j];

        if (balaToca(b, o->x, o->y, o->largura, o->altura) == false) continue;
        if (o->tipo == TIPO_BLOQUEIO) return true;
        if (o->solid == 0 && o->tipo != TIPO_MADEIRA) return true;
    }

    Codigo resto;
    codigoSemPrimeiro(&b->codigo, &resto);

    for (int j = 0; j < c->quantosInimigos; j++) {
        Enemie* e = c->inimigos[j];

        if (e == b->sentinela || e->carregado || e->tipo == INIMIGO_CAIXA) continue;
        if (balaToca(b, e->x, e->y, e->largura, e->altura) == false) continue;

        if (e->bloqueado == false) {
            if (e->tipo == INIMIGO_SENTINELA && e->mudar == 0) sentinelaReceber(e, &b->codigo);
            else if (resto.quantos > 0) execucaoIniciar(&e->exec, &resto);
        }
        return true;
    }

    //robôs abandonados (o último jogador é o humano)
    for (int j = 0; j < c->quantosPlayers - 1; j++) {
        Player* p = &c->jogador[j];

        if (p->active == false || p->inUse || p->virouBloco || p->carregado) continue;
        if (balaToca(b, p->x, p->y, p->largura, p->altura * 2) == false) continue;

        if (resto.quantos > 0) execucaoIniciar(&p->exec, &resto);
        return true;
    }

    return false;
}

static void sentinelasEBalas(Cenario* c) {

    //A arma da sentinela mira no jogador quando ele está perto; longe, aponta para o lado
    //em que ela está virada. Atira a cada 2 segundos. Seguindo, só mira (não atira)

    Player* alvo = &c->jogador[*c->pa];

    for (int i = 0; i < c->quantosInimigos; i++) {
        Enemie* e = c->inimigos[i];

        if (e->tipo != INIMIGO_SENTINELA || e->mudar != 0) continue;

        float pivoX = e->x + e->largura / 2;
        float pivoY = e->y + BRACO_SENTINELA_Y;

        //Replicadora: o braço fica parado (só gira com Girar), não atira no jogador
        //e, quando recebe um código, atira uma vez um tiro que leva esse código
        if (e->replicador == true) {
            e->mira = e->anguloArma * (float)ALLEGRO_PI / 4;
            e->tempo = 0;

            if (e->disparo > 0 && --e->disparo == 0) {
                Bala* b = balaCriar(c, pivoX + cosf(e->mira) * 22, pivoY + sinf(e->mira) * 22,
                    cosf(e->mira) * 8, sinf(e->mira) * 8, 0, e);
                if (b != 0) {
                    b->replica = true;
                    b->codigo = e->copia;
                }
            }
            continue;
        }
        float dx = alvo->x + alvo->largura / 2 - pivoX;
        float dy = alvo->y + alvo->altura - pivoY;

        if (e->mov.seguindo == true || (alvo->active && dx * dx + dy * dy <= (float)ALCANCE_MIRA * ALCANCE_MIRA)) {
            e->mira = atan2f(dy, dx);
        }
        else e->mira = e->velocidade >= 0 ? 0 : (float)ALLEGRO_PI;

        if (e->mov.seguindo == true) {      //inofensiva
            e->tempo = 0;
            continue;
        }

        if (++e->tempo >= 2 * TICKS_POR_SEGUNDO) {
            e->tempo = 0;
            balaCriar(c, pivoX + cosf(e->mira) * 22, pivoY + sinf(e->mira) * 22,
                cosf(e->mira) * 8, sinf(e->mira) * 8, 0, e);
        }
    }

    for (int i = 0; i < MAX_BALAS; i++) {
        Bala* b = &c->balas[i];

        for (int passo = 0; passo < 3 && b->ativa; passo++) {

            b->x += b->velX / 3;
            b->y += b->velY / 3;

            if (b->x < 0 || b->x > LARGURA_TELA || b->y < 0 || b->y > ALTURA_TELA) b->ativa = false;

            if (b->ativa && b->replica) {
                if (balaDeCodigo(c, b)) b->ativa = false;
                continue;
            }

            for (int j = 0; j < c->quantasPlataformas && b->ativa; j++) {
                Platform* o = c->plataformas[j];

                if (o == b->canhao || o->solid != 0 || o->tipo == TIPO_MADEIRA || balaToca(b, o->x, o->y, o->largura, o->altura) == false) continue;

                if (o->tipo == TIPO_BARREIRA) {     //a bala destrói a barreira
                    o->destruido = true;
                    platformAtualizarSolid(o);
                }
                b->ativa = false;
            }

            for (int j = 0; j < c->quantosPlayers && b->ativa; j++) {
                Player* p = &c->jogador[j];

                if (p->active == false || p->carregado || balaToca(b, p->x, p->y, p->largura, p->altura * 2) == false) continue;

                if (p->virouBloco == false) acertarCorpo(c, j);
                b->ativa = false;
            }

            for (int j = 0; j < c->quantosInimigos && b->ativa; j++) {
                Enemie* e = c->inimigos[j];

                if (e != b->sentinela && e->mudar != 0 && balaToca(b, e->x, e->y, e->largura, e->altura)) b->ativa = false;
            }
        }
    }
}

//Relógios dos sprites animados e as folhas da porta temporizada correndo
static void animacoes(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* pl = c->plataformas[i];

        pl->quadro = (pl->quadro + 1) % 24;

        //Esteira que muda de lado sozinha (parada, o relógio também para)
        if (pl->tipo == TIPO_ESTEIRA && pl->periodo > 0 && pl->ligado == true && ++pl->relogio >= pl->periodo) {
            pl->relogio = 0;
            pl->sentido = -pl->sentido;
        }

        if (pl->tipo != TIPO_PORTA_TEMPO) continue;

        if (pl->aberto == true && pl->abertura < 11) pl->abertura++;
        if (pl->aberto == false && pl->abertura > 0) pl->abertura--;
    }
}

//Buracos: quem cai para fora da tela se perde
static void buracos(Cenario* c) {

    for (int i = 0; i < c->quantosPlayers; i++) {
        Player* p = &c->jogador[i];

        if (p->active && p->y > ALTURA_TELA) {
            p->protegido = false;       //no buraco não há proteção
            p->carregado = false;
            p->virouBloco = false;
            acertarCorpo(c, i);
        }
    }

    for (int i = 0; i < c->quantosInimigos; i++) {
        Enemie* e = c->inimigos[i];

        if (e->y > ALTURA_TELA) {       //fica parado fora da tela
            e->y = ALTURA_TELA + 200;
            e->velY = 0;
            e->velocidade = 0;
            e->parado = true;
            e->exec.rodando = false;
            e->mov.restante = 0;
            e->mov.seguindo = false;
        }
    }
}

void objetosAtualizar(Cenario* c, ALLEGRO_EVENT event) {

    if (event.type != ALLEGRO_EVENT_TIMER) return;

    bool acertou[MAX_PLATAFORMAS] = { false };

    animacoes(c);
    portasTemporizadas(c);
    efeitosDoChao(c);
    ventiladoresEImas(c);

    //O quanto cada plataforma andou neste timer já foi usado pelo ímã
    for (int i = 0; i < c->quantasPlataformas; i++) c->plataformas[i]->andouX = 0;
    teleportes(c);

    for (int i = 0; i < c->quantosInimigos; i++) posicionarCarga(c->inimigos[i]);

    lasers(c, acertou);
    botoes(c, acertou);
    portasPeloBotao(c);
    pontesPeloBotao(c);
    chamas(c);
    espinhos(c);
    sentinelasEBalas(c);
    buracos(c);
    fabricas(c);
}

//Raio entre os pontos do caminho. Nos espelhos entra o sprite da curva
static void laserDraw(Cenario* c, int i) {

    ALLEGRO_BITMAP* folha = c->plataformas[i]->bloco;
    int n = c->laserPontos[i];

    for (int k = 1; k < n; k++) {

        float ax = c->laserX[i][k - 1];
        float ay = c->laserY[i][k - 1];
        float vx = c->laserX[i][k] - ax;
        float vy = c->laserY[i][k] - ay;
        float tamanho = fabsf(vx) + fabsf(vy);      //o raio só anda na horizontal ou na vertical

        if (tamanho <= 0) continue;

        float ux = vx / tamanho;
        float uy = vy / tamanho;
        float angulo = atan2f(uy, ux);

        int comeco = k == 1 ? 16 : 18;                  //ponta do emissor ou fim da curva anterior
        int fim = (int)tamanho - (k < n - 1 ? 18 : 0);  //deixa lugar para a curva

        for (int d = comeco; d < fim; d += 36) {
            int pedaco = fim - d < 36 ? fim - d : 36;

            desenharGirado(folha, 72, 339, pedaco, 6, pedaco / 2.0f, 3,
                ax + ux * (d + pedaco / 2.0f), ay + uy * (d + pedaco / 2.0f), angulo, 0);
        }

        if (k < n - 1) {    //há um espelho no ponto k

            float wx = c->laserX[i][k + 1] - c->laserX[i][k];
            float wy = c->laserY[i][k + 1] - c->laserY[i][k];

            //Os dois braços da curva: de onde o raio veio e para onde vai.
            //No sprite original eles são esquerda e baixo: soma (-1, +1)
            int somaX = (ux < -0.5f ? 1 : (ux > 0.5f ? -1 : 0)) + (wx > 0 ? 1 : (wx < 0 ? -1 : 0));
            int somaY = (uy < -0.5f ? 1 : (uy > 0.5f ? -1 : 0)) + (wy > 0 ? 1 : (wy < 0 ? -1 : 0));

            int quartos = 0;                                //esquerda + baixo
            if (somaX < 0 && somaY < 0) quartos = 1;        //cima + esquerda
            if (somaX > 0 && somaY < 0) quartos = 2;        //direita + cima
            if (somaX > 0 && somaY > 0) quartos = 3;        //baixo + direita

            desenharGirado(folha, 36, 375, 21, 21, 18, 3, c->laserX[i][k], c->laserY[i][k], quartos * (float)ALLEGRO_PI / 2, 0);
        }
    }
}

void objetosDraw(Cenario* c) {

    for (int i = 0; i < c->quantasPlataformas; i++) {
        if (c->laserPontos[i] > 1) laserDraw(c, i);
    }

    //Receptores depois dos lasers, para o raio terminar embaixo da placa
    for (int i = 0; i < c->quantasPlataformas; i++) {
        Platform* r = c->plataformas[i];

        if (r->tipo == TIPO_RECEPTOR && r->angulo == 4) {      //de lado: a placa girada, aberta para a esquerda
            al_draw_tinted_scaled_rotated_bitmap_region(r->bloco, 220, 165, 36, 15, al_map_rgb(255, 255, 255),
                18, 7.5f, r->x + 7.5f, r->y + 18, 1, 1, -ALLEGRO_PI / 2, 0);
        }
        else if (r->tipo == TIPO_RECEPTOR) al_draw_bitmap_region(r->bloco, 220, 165, 36, 15, r->x, r->y, 0);
    }

    for (int i = 0; i < MAX_BALAS; i++) {
        Bala* b = &c->balas[i];

        if (b->ativa == false) continue;

        //bala de canhão (folha dos blocos) ou tiro da sentinela (folha dos inimigos), pelo centro
        if (b->canhao != 0) desenharGirado(b->canhao->bloco, 78, 258, 24, 24, 12, 12, b->x, b->y, 0, 0);
        else if (b->sentinela != 0) desenharGirado(b->sentinela->inimigo, 111, 303, 8, 8, 4, 4, b->x, b->y, 0, 0);
    }
}
