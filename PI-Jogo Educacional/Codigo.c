#include "Codigo.h"
#include <string.h>
#include <stdlib.h>

static bool abreBloco(TipoBloco tipo) {
    return tipo == BLOCO_SE || tipo == BLOCO_POR || tipo == BLOCO_ENQUANTO;
}

//--------------------------------------------------
//  Regras de liberação (seguem o plano das 15 fases)
//--------------------------------------------------

bool comandoDaArma(Comando comando, int arma) {

    //Comandos que as duas armas têm
    if (comando == COMANDO_PARAR || comando == COMANDO_INVERTER || comando == COMANDO_ESPERAR) return true;

    bool deEntidade = comando == COMANDO_TRANSFORMAR || comando == COMANDO_ANDAR || comando == COMANDO_PULAR ||
        comando == COMANDO_CARREGAR || comando == COMANDO_SOLTAR || comando == COMANDO_SEGUIR;

    if (arma == ARMA_ENTIDADES) return deEntidade;
    return deEntidade == false;
}

//Com COMANDOS_TODOS_LIBERADOS, os comandos não dependem mais da fase.
//As fichas de blocos e inimigos do Guia continuam seguindo a fase
int nivelDosComandos(int nivel) {
    return COMANDOS_TODOS_LIBERADOS ? NIVEL_TUDO : nivel;
}

bool comandoLiberado(Comando comando, int nivel) {

    nivel = nivelDosComandos(nivel);

    if (comando == COMANDO_TRANSFORMAR) return nivel >= 1;
    if (comando == COMANDO_MOVER || comando == COMANDO_PARAR) return nivel >= 2;
    if (comando == COMANDO_GIRAR || comando == COMANDO_ATIVAR || comando == COMANDO_DESATIVAR) return nivel >= 3;
    if (comando == COMANDO_ANDAR || comando == COMANDO_PULAR) return nivel >= 4;
    if (comando == COMANDO_INVERTER) return nivel >= 7;
    if (comando == COMANDO_CARREGAR || comando == COMANDO_SOLTAR) return nivel >= 9;
    if (comando == COMANDO_ESPERAR) return nivel >= 11;
    if (comando == COMANDO_DESCARREGAR) return nivel >= 13;
    return nivel >= NIVEL_TUDO;     //Seguir: extra
}

bool sensorLiberado(Sensor sensor, int nivel) {

    nivel = nivelDosComandos(nivel);

    if (sensor <= SENSOR_INDO_BAIXO) return nivel >= 6;
    if (sensor == SENSOR_CARREGANDO) return nivel >= 9;
    return nivel >= 8;
}

bool tipoLiberado(TipoBloco tipo, int nivel) {

    nivel = nivelDosComandos(nivel);

    if (tipo == BLOCO_SE) return nivel >= 6;
    if (tipo == BLOCO_SENAO) return nivel >= 7;
    if (tipo == BLOCO_POR) return nivel >= 11;
    if (tipo == BLOCO_ENQUANTO) return nivel >= 13;
    return true;
}

//O programa inteiro pode ser montado neste nível? (usado quando a tecla L desliga)
bool codigoPermitido(Codigo* c, int nivel) {

    nivel = nivelDosComandos(nivel);

    int comandos = 0;
    int dentro = 0;

    for (int i = 0; i < c->quantos; i++) {
        Bloco* b = &c->blocos[i];

        if (b->tipo == BLOCO_FIM) {
            dentro--;
            continue;
        }
        if (tipoLiberado(b->tipo, nivel) == false) return false;

        if (b->tipo == BLOCO_COMANDO) {
            if (comandoLiberado(b->comando, nivel) == false) return false;
            comandos++;
        }
        if (b->tipo == BLOCO_SE || b->tipo == BLOCO_ENQUANTO) {
            if (sensorLiberado(b->sensor, nivel) == false || (b->negado && nivel < 13)) return false;
        }
        if (abreBloco(b->tipo)) {
            if (nivel < 9 && dentro >= 1) return false;
            dentro++;
        }
    }

    return nivel >= 3 || comandos <= 1;
}

//--------------------------------------------------
//  Montagem do programa
//  O programa é uma lista. se/por/enquanto sempre têm um FIM
//--------------------------------------------------

void codigoLimpar(Codigo* c) {
    memset(c, 0, sizeof(*c));
}

//Procura o FIM de um se/por/enquanto (ou, a partir de um senão, o FIM do se)
int codigoFimDe(Codigo* c, int posicao) {
    int nivel = 0;
    int i = posicao;

    if (c->blocos[posicao].tipo == BLOCO_SENAO) {
        nivel = 1;
        i++;
    }

    for (; i < c->quantos; i++) {
        if (abreBloco(c->blocos[i].tipo)) nivel++;
        if (c->blocos[i].tipo == BLOCO_FIM) {
            nivel--;
            if (nivel == 0) return i;
        }
    }

    return c->quantos - 1;
}

//Faz o contrário: dado um FIM, procura onde o bloco começou
int codigoAberturaDe(Codigo* c, int fim) {
    int nivel = 0;

    for (int i = fim; i >= 0; i--) {
        if (c->blocos[i].tipo == BLOCO_FIM) nivel++;
        if (abreBloco(c->blocos[i].tipo)) {
            nivel--;
            if (nivel == 0) return i;
        }
    }

    return 0;
}

//Retorna a posição do senão de um se, ou -1
int codigoSenaoDe(Codigo* c, int se) {
    int nivel = 0;

    for (int i = se + 1; i < c->quantos; i++) {
        TipoBloco tipo = c->blocos[i].tipo;

        if (abreBloco(tipo)) nivel++;
        else if (tipo == BLOCO_FIM) {
            if (nivel == 0) return -1;
            nivel--;
        }
        else if (tipo == BLOCO_SENAO && nivel == 0) return i;
    }

    return -1;
}

//Quantos blocos existem "em volta" de uma linha (usado no recuo do menu)
int codigoNivel(Codigo* c, int posicao) {
    int nivel = 0;

    for (int i = 0; i < posicao; i++) {
        if (abreBloco(c->blocos[i].tipo)) nivel++;
        if (c->blocos[i].tipo == BLOCO_FIM) nivel--;
    }

    if (c->blocos[posicao].tipo == BLOCO_FIM || c->blocos[posicao].tipo == BLOCO_SENAO) nivel--;

    return nivel;
}

//Empurra as linhas para baixo, abrindo espaço
static void abrirEspaco(Codigo* c, int posicao, int quantas) {
    for (int i = c->quantos - 1; i >= posicao; i--) {
        c->blocos[i + quantas] = c->blocos[i];
    }

    memset(&c->blocos[posicao], 0, quantas * sizeof(Bloco));
    c->quantos += quantas;
}

//O código que transforma a sentinela em replicadora começa com Seguir
bool codigoComecaComSeguir(Codigo* c) {
    return c->quantos > 0 && c->blocos[0].tipo == BLOCO_COMANDO && c->blocos[0].comando == COMANDO_SEGUIR;
}

//Copia o programa sem o primeiro bloco (o tiro da replicadora "ignora o Seguir" em quem não é sentinela)
void codigoSemPrimeiro(Codigo* origem, Codigo* destino) {
    destino->quantos = 0;
    for (int i = 1; i < origem->quantos; i++) destino->blocos[destino->quantos++] = origem->blocos[i];
}

//Insere depois da linha "depois" (-1 = no início). Retorna a linha nova, ou -1
int codigoTamanho(Codigo* c) {
    int n = 0;
    for (int i = 0; i < c->quantos; i++) {
        if (c->blocos[i].tipo != BLOCO_FIM) n++;
    }
    return n;
}

int codigoInserir(Codigo* c, int depois, TipoBloco tipo, Comando comando, int nivel) {

    nivel = nivelDosComandos(nivel);

    if (tipo == BLOCO_FIM || tipoLiberado(tipo, nivel) == false) return -1;

    if (tipo == BLOCO_COMANDO) {
        if (comandoLiberado(comando, nivel) == false) return -1;
        if (nivel < 3 && c->quantos >= 1) return -1;    //antes da fase 3 não há fila
    }

    if (depois >= c->quantos) depois = c->quantos - 1;
    int posicao = depois + 1;

    if (tipo == BLOCO_SENAO) {
        //Procura o "se" que está em volta da linha selecionada
        int se = -1;

        for (int i = depois; i >= 0; i--) {
            if (c->blocos[i].tipo == BLOCO_SE && codigoFimDe(c, i) >= posicao) {
                se = i;
                break;
            }
        }

        if (se < 0 || codigoSenaoDe(c, se) >= 0 || c->quantos + 1 > MAX_BLOCOS_CODIGO) return -1;

        posicao = codigoFimDe(c, se);       //o senão entra antes do FIM
        abrirEspaco(c, posicao, 1);
        c->blocos[posicao].tipo = BLOCO_SENAO;
        return posicao;
    }

    int tamanho = abreBloco(tipo) ? 2 : 1;
    if (c->quantos + tamanho > MAX_BLOCOS_CODIGO) return -1;

    if (abreBloco(tipo)) {
        int dentro = 0;

        for (int i = 0; i < posicao; i++) {
            if (abreBloco(c->blocos[i].tipo)) dentro++;
            if (c->blocos[i].tipo == BLOCO_FIM) dentro--;
        }

        if (dentro >= MAX_NIVEL_CODIGO) return -1;
        if (nivel < 9 && dentro >= 1) return -1;    //um dentro do outro: fase 9
    }

    abrirEspaco(c, posicao, tamanho);

    Bloco* b = &c->blocos[posicao];
    b->tipo = tipo;
    b->comando = comando;
    b->direcao = DIRECAO_DIREITA;
    b->valor = (tipo == BLOCO_POR) ? 3 : 1;
    b->sensor = SENSOR_PARADO;
    b->negado = false;

    if (tipo == BLOCO_COMANDO && comando == COMANDO_PULAR) b->direcao = DIRECAO_CIMA;
    if (abreBloco(tipo)) c->blocos[posicao + 1].tipo = BLOCO_FIM;

    return posicao;
}

//Remove as linhas de "inicio" até "fim"
static void cortar(Codigo* c, int inicio, int fim) {
    int quantas = fim - inicio + 1;

    for (int i = fim + 1; i < c->quantos; i++) {
        c->blocos[i - quantas] = c->blocos[i];
    }

    c->quantos -= quantas;
}

void codigoRemover(Codigo* c, int posicao) {
    if (posicao < 0 || posicao >= c->quantos) return;

    if (c->blocos[posicao].tipo == BLOCO_FIM) posicao = codigoAberturaDe(c, posicao);

    if (abreBloco(c->blocos[posicao].tipo)) cortar(c, posicao, codigoFimDe(c, posicao));    //leva o conteúdo junto
    else if (c->blocos[posicao].tipo == BLOCO_SENAO) cortar(c, posicao, codigoFimDe(c, posicao) - 1);
    else cortar(c, posicao, posicao);
}

//--------------------------------------------------
//  Execução
//  Nunca trava o jogo: anda um pouco a cada timer e devolve o controle
//--------------------------------------------------

static void esquecerLacos(Execucao* ex, int inicio, int fim) {
    for (int i = inicio; i <= fim && i < MAX_BLOCOS_CODIGO; i++) {
        ex->porRestante[i] = -1;
        ex->ticksEnquanto[i] = -1;
        ex->voltas[i] = 0;
    }
}

void execucaoReiniciar(Execucao* ex) {
    memset(ex, 0, sizeof(*ex));
    esquecerLacos(ex, 0, MAX_BLOCOS_CODIGO - 1);
}

void execucaoIniciar(Execucao* ex, Codigo* c) {
    execucaoReiniciar(ex);
    ex->codigo = *c;
    ex->rodando = c->quantos > 0;
}

void execucaoAvisar(Execucao* ex, Aviso aviso) {
    ex->aviso = aviso;
    ex->tempoAviso = TICKS_POR_SEGUNDO * 2;
}

void execucaoProximo(Execucao* ex) {
    ex->blocoAtual++;
    ex->emAcao = false;

    if (ex->blocoAtual >= ex->codigo.quantos) ex->rodando = false;
}

static void superaquecer(Execucao* ex) {
    ex->rodando = false;
    ex->emAcao = false;
    ex->interrompeu = true;
    execucaoAvisar(ex, AVISO_SUPERAQUECEU);
}

static bool condicao(Bloco* b, bool sensores[]) {
    if (b->negado == true) return !sensores[b->sensor];
    return sensores[b->sensor];
}

//Resolve se/senão/por/enquanto/esperar.
//Retorna o comando que o alvo deve fazer neste timer, ou NULL se não há comando agora
Bloco* execucaoPasso(Execucao* ex, bool sensores[]) {

    ex->interrompeu = false;

    if (ex->tempoAviso > 0) ex->tempoAviso--;

    if (ex->rodando == false) return 0;

    Codigo* c = &ex->codigo;

    //1) tempo máximo dentro de um "enquanto"

    for (int i = 0; i < c->quantos; i++) {
        if (c->blocos[i].tipo == BLOCO_ENQUANTO && ex->ticksEnquanto[i] >= 0) {
            ex->ticksEnquanto[i]++;

            if (ex->ticksEnquanto[i] > LIMITE_TICKS_ENQUANTO) {
                superaquecer(ex);
                return 0;
            }
        }
    }

    //2) comando Esperar em andamento

    if (ex->espera > 0) {
        ex->espera--;
        if (ex->espera > 0) return 0;
        ex->blocoAtual++;
    }

    //3) um comando em andamento continua sem testar as condições de novo

    if (ex->emAcao == true) return &c->blocos[ex->blocoAtual];

    //4) percorre os blocos de controle até achar um comando

    for (int passos = 0; passos < MAX_BLOCOS_CODIGO * 2; passos++) {

        if (ex->blocoAtual >= c->quantos) {
            ex->rodando = false;
            return 0;
        }

        int atual = ex->blocoAtual;
        Bloco* b = &c->blocos[atual];

        if (b->tipo == BLOCO_COMANDO) {

            if (b->comando == COMANDO_ESPERAR) {
                ex->espera = b->valor * TICKS_POR_SEGUNDO;
                return 0;
            }
            return b;
        }
        else if (b->tipo == BLOCO_SE) {

            if (condicao(b, sensores)) ex->blocoAtual++;
            else {
                int senao = codigoSenaoDe(c, atual);
                ex->blocoAtual = (senao >= 0 ? senao : codigoFimDe(c, atual)) + 1;
            }
        }
        else if (b->tipo == BLOCO_SENAO) {
            //chegou aqui pelo lado verdadeiro: pula o resto do se
            ex->blocoAtual = codigoFimDe(c, atual) + 1;
        }
        else if (b->tipo == BLOCO_POR) {        //repete o que está dentro "valor" vezes

            if (ex->porRestante[atual] < 0) ex->porRestante[atual] = b->valor;
            ex->blocoAtual++;
        }
        else if (b->tipo == BLOCO_ENQUANTO) {

            if (condicao(b, sensores)) {
                if (ex->ticksEnquanto[atual] < 0) ex->ticksEnquanto[atual] = 0;
                ex->blocoAtual++;
            }
            else {
                int fim = codigoFimDe(c, atual);
                esquecerLacos(ex, atual, fim);
                ex->blocoAtual = fim + 1;
            }
        }
        else {  //BLOCO_FIM

            int inicio = codigoAberturaDe(c, atual);

            if (c->blocos[inicio].tipo == BLOCO_POR) {
                ex->porRestante[inicio]--;      //terminou uma volta

                if (ex->porRestante[inicio] > 0) {
                    esquecerLacos(ex, inicio + 1, atual - 1);
                    ex->blocoAtual = inicio + 1;
                    return 0;                   //a próxima volta fica para o próximo timer
                }
                esquecerLacos(ex, inicio, atual);   //acabaram as voltas: segue depois do FIM
                ex->blocoAtual = atual + 1;
                continue;
            }
            if (c->blocos[inicio].tipo == BLOCO_ENQUANTO) {
                esquecerLacos(ex, inicio + 1, atual - 1);
                ex->voltas[inicio]++;

                if (ex->voltas[inicio] >= LIMITE_VOLTAS) superaquecer(ex);
                else ex->blocoAtual = inicio;
                return 0;
            }
            ex->blocoAtual++;
        }
    }

    return 0;
}

void sensoresPreencher(bool sensores[], bool parado, int dirX, int dirY, bool inimigo, bool robo, bool caminhoLivre) {

    //Começam falsos; cada alvo preenche depois os que só ele sabe responder
    for (int i = 0; i < SENSOR_TOTAL; i++) sensores[i] = false;

    sensores[SENSOR_PARADO] = parado;
    sensores[SENSOR_INDO_ESQUERDA] = dirX < 0;
    sensores[SENSOR_INDO_DIREITA] = dirX > 0;
    sensores[SENSOR_INDO_CIMA] = dirY < 0;
    sensores[SENSOR_INDO_BAIXO] = dirY > 0;
    sensores[SENSOR_EH_INIMIGO] = inimigo;
    sensores[SENSOR_EH_ROBO] = robo;
    sensores[SENSOR_CAMINHO_LIVRE] = caminhoLivre;
}

//--------------------------------------------------
//  Movimento
//--------------------------------------------------

void movimentoComecar(Movimento* mov, int movX, int movY, int distancia, int x, int y) {
    mov->movX = movX;
    mov->movY = movY;
    mov->restante = distancia;
    mov->origemX = x;
    mov->origemY = y;
    mov->ultimoX = movX;
    mov->ultimoY = movY;
    mov->pulando = false;
    mov->seguindo = false;
}

//Inverter: volta até onde o último movimento começou. false = não há para onde voltar
bool movimentoInverter(Movimento* mov, int x, int y) {

    if (mov->ultimoY != 0) {
        if (mov->origemY == y) return false;
        movimentoComecar(mov, 0, mov->origemY > y ? 1 : -1, abs(mov->origemY - y), x, y);
        return true;
    }

    if (mov->ultimoX != 0) {
        if (mov->origemX == x) return false;
        movimentoComecar(mov, mov->origemX > x ? 1 : -1, 0, abs(mov->origemX - x), x, y);
        return true;
    }

    return false;
}
