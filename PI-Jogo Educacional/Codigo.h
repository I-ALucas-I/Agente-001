#ifndef CODIGO_H
#define CODIGO_H

#include <stdbool.h>

#define MAX_BLOCOS_CODIGO 18    // linhas que cabem em um programa
#define MAX_NIVEL_CODIGO 4      // blocos um dentro do outro
#define TICKS_POR_SEGUNDO 30    // mesmo valor do seu timer
#define LIMITE_VOLTAS 40        // enquanto: voltas até superaquecer
#define LIMITE_TICKS_ENQUANTO (30 * TICKS_POR_SEGUNDO)
#define NIVEL_TUDO 16           // libera todos os blocos (para testes)

//true = todos os comandos, controles (Se, Senão, Por, Enquanto) e sensores liberados em qualquer fase.
//false = cada um aparece a partir da sua fase, como antes
#define COMANDOS_TODOS_LIBERADOS true

#define ARMA_ENTIDADES 0        // botão esquerdo do mouse
#define ARMA_BLOCOS 1           // botão direito do mouse

typedef enum {
    BLOCO_COMANDO,
    BLOCO_SE,
    BLOCO_SENAO,
    BLOCO_POR,
    BLOCO_ENQUANTO,
    BLOCO_FIM           // criado sozinho: marca onde o se/por/enquanto termina
} TipoBloco;

typedef enum {
    COMANDO_TRANSFORMAR,
    COMANDO_MOVER,
    COMANDO_PARAR,
    COMANDO_GIRAR,
    COMANDO_ATIVAR,    
    COMANDO_DESATIVAR, 
    COMANDO_ANDAR,
    COMANDO_PULAR,
    COMANDO_INVERTER,
    COMANDO_CARREGAR,  
    COMANDO_SOLTAR,    
    COMANDO_ESPERAR,
    COMANDO_DESCARREGAR,
    COMANDO_SEGUIR,
    COMANDO_TOTAL
} Comando;

typedef enum {
    SENSOR_PARADO,
    SENSOR_LIGADO,
    SENSOR_INDO_ESQUERDA,
    SENSOR_INDO_DIREITA,
    SENSOR_INDO_CIMA,
    SENSOR_INDO_BAIXO,
    SENSOR_EH_INIMIGO,
    SENSOR_EH_ROBO,
    SENSOR_EH_DRONE,   
    SENSOR_EH_CARREGADOR,
    SENSOR_TEM_BATERIA,
    SENSOR_SOBRE_BOTAO,
    SENSOR_CAMINHO_LIVRE,
    SENSOR_CARREGANDO, 
    SENSOR_TOTAL
} Sensor;

typedef enum {
    DIRECAO_DIREITA,
    DIRECAO_ESQUERDA,
    DIRECAO_CIMA,
    DIRECAO_BAIXO
} Direcao;

//No Mover a primeira opção é "para a frente": anda para onde a seta da plataforma aponta
#define DIRECAO_FRENTE DIRECAO_DIREITA

typedef enum {
    AVISO_NENHUM,
    AVISO_IMPOSSIVEL,       // o alvo não sabe fazer o comando
    AVISO_SUPERAQUECEU      // enquanto que não termina
} Aviso;

// Um bloco do menu de programação (uma linha do programa)
typedef struct {

    TipoBloco tipo;
    Comando comando;    // usado em BLOCO_COMANDO
    Direcao direcao;
    int valor;          // quadrados da grid (36 pixels) ou segundos
    Sensor sensor;      // usado em se e enquanto
    bool negado;        // "não"

} Bloco;

// O programa montado em uma arma
typedef struct {

    Bloco blocos[MAX_BLOCOS_CODIGO];
    int quantos;

} Codigo;

// O programa rodando em um inimigo, corpo ou plataforma
typedef struct {

    Codigo codigo;      // cópia do programa da arma
    int blocoAtual;
    bool rodando;
    bool emAcao;        // true enquanto o comando atual não terminou
    bool interrompeu;   // o tempo de um "por" acabou: o alvo deve parar a ação
    int espera;         // ticks que faltam no comando Esperar
    int porRestante[MAX_BLOCOS_CODIGO];     // voltas que faltam em cada "por" (-1 = não começou)
    int voltas[MAX_BLOCOS_CODIGO];          // voltas de cada "enquanto"
    int ticksEnquanto[MAX_BLOCOS_CODIGO];   // -1 = fora do "enquanto"
    Aviso aviso;
    int tempoAviso;

} Execucao;

// O movimento do alvo. Fica separado do programa: um tiro novo troca o programa,
// mas o movimento continua até algum comando mudar (assim "indo para a esquerda" funciona)
typedef struct {

    int movX;           // -1, 0 ou 1
    int movY;
    int restante;       // pixels que faltam
    int origemX;        // onde o último movimento começou (usado pelo Inverter)
    int origemY;
    int ultimoX;        // direção do último movimento
    int ultimoY;
    bool pulando;
    bool seguindo;

} Movimento;

//Regras de liberação por fase
bool comandoDaArma(Comando comando, int arma);
bool comandoLiberado(Comando comando, int nivel);
bool sensorLiberado(Sensor sensor, int nivel);
bool tipoLiberado(TipoBloco tipo, int nivel);
bool codigoPermitido(Codigo* c, int nivel);
int nivelDosComandos(int nivel);    // o nível que vale para os comandos (NIVEL_TUDO se estão todos liberados)
int codigoTamanho(Codigo* c);         // blocos do programa (sem contar os "fim")
bool codigoComecaComSeguir(Codigo* c);
void codigoSemPrimeiro(Codigo* origem, Codigo* destino);     // o mesmo programa sem o primeiro bloco

//Montagem do programa (usada pelo menu)
void codigoLimpar(Codigo* c);
int codigoInserir(Codigo* c, int depois, TipoBloco tipo, Comando comando, int nivel);
void codigoRemover(Codigo* c, int posicao);
int codigoFimDe(Codigo* c, int posicao);
int codigoAberturaDe(Codigo* c, int fim);
int codigoSenaoDe(Codigo* c, int se);
int codigoNivel(Codigo* c, int posicao);

//Execução
void execucaoReiniciar(Execucao* ex);
void execucaoIniciar(Execucao* ex, Codigo* c);
Bloco* execucaoPasso(Execucao* ex, bool sensores[]);    // chamar 1 vez por timer
void execucaoProximo(Execucao* ex);
void execucaoAvisar(Execucao* ex, Aviso aviso);
void sensoresPreencher(bool sensores[], bool parado, int dirX, int dirY, bool inimigo, bool robo, bool caminhoLivre);

//Movimento
void movimentoComecar(Movimento* mov, int movX, int movY, int distancia, int x, int y);
bool movimentoInverter(Movimento* mov, int x, int y);

#endif
