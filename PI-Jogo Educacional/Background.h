#ifndef BACKGROUND_H
#define BACKGROUND_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include "Codigo.h"

void background(int *larguraTela, int *alturaTela);

//Tipos novos (etapa 5). De 0 a 4 continuam os seus:
//0 grama, 1 debug, 2 madeira, 3 imagem inteira, 4 renascimento
typedef enum {
	TIPO_BOTAO = 5,
	TIPO_FIREWALL,		//lança-chamas (substituiu a porta)
	TIPO_BARREIRA,
	TIPO_PONTE,
	TIPO_CANHAO,
	TIPO_VENTILADOR,
	TIPO_LASER,
	TIPO_ESPELHO,
	TIPO_ESTEIRA,
	TIPO_FRAGIL,
	TIPO_PORTA_TEMPO,
	TIPO_GERADOR,
	TIPO_IMA,
	TIPO_MOLA,
	TIPO_TELEPORTE,
	TIPO_MOVEL,			//plataforma móvel: a única que anda com Mover
	TIPO_BLOQUEIO,		//área de interferência: tiros que entram nela se perdem
	TIPO_PLACA,			//placa de fim (só desenho)
	TIPO_RECEPTOR,		//receptor de laser: só liga com o laser vindo de cima
	TIPO_ESPINHO,		//espinhos: matam o jogador e os robôs que encostarem (montar com espinhoMontar)
	TIPO_FABRICA		//fábrica de inimigos (2 x 2): solta patrulhas pela boca, gastando bateria
} TipoObjeto;

#define TIPO_MADEIRA 2		//plataforma de madeira: só o topo tem colisão
#define MAX_BATERIA 5		//gerador: a luz do meio + 4 luzes pequenas
#define MAX_LIGACOES 4		//botão: alvos além do primeiro

#define TEMPO_PORTA (3 * 30)		//porta temporizada: 3 segundos a 30 por segundo
#define ESPESSURA_LANCA 16			//altura do desenho do lança-chamas

typedef struct Platform {

	int x;
	int y;
	int largura;
	int altura;
	int tipo;
	int solid;
	ALLEGRO_BITMAP* bloco;
	bool programavel;	// pode receber um programa da arma de blocos
	Execucao exec;		// programa rodando nesta plataforma
	Movimento mov;		// movimento pedido pelo programa

	//Usados pelos objetos da etapa 5 (platform() zera todos)
	int angulo;			// 0 direita, 2 baixo, 4 esquerda, 6 cima (canhão usa de 0 a 7). Espelho: 0 "/" e 1 "\\"
	int sentido;		// 1 ou -1: esteira e plataforma que vai e volta
	bool ligado;		// ventilador, laser, esteira e ímã
	bool aberto;		// portas
	bool pressionado;	// botão
	bool destruido;		// barreira destruída ou piso frágil quebrado
	int tempo;			// porta temporizada (quanto falta) e piso frágil (quanto já aguentou)
	int bateria;		// gerador
	struct Platform* ligacao;	// botão -> porta, gerador -> barreira, teleporte -> par
	struct Platform* outrasLigacoes[MAX_LIGACOES];	// botão ligado a mais de um alvo (além de "ligacao")
	int quantasLigacoes;		// quantas outras ligações o botão tem
	bool vaiEVem;		// plataforma que anda sozinha entre limiteMin e limiteMax
	int limiteMin;
	int limiteMax;
	int ladoPonte;		// ponte: 1 cresce para a direita, -1 para a esquerda
	int ladoPonteY;		// ponte em pé: 1 cresce para baixo, -1 para cima, 0 = deitada
	int larguraMaxima;	// ponte
	int andouX;			// quanto andou de lado no último timer (o ímã leva junto quem está preso)
	int comprimento;	// firewall: tamanho das chamas em pixels
	int quadro;			// relógio das animações (esteira e ventilador)
	int abertura;		// porta temporizada: quanto as folhas já correram
	int periodo;		// esteira que alterna: ticks entre uma troca de lado e outra (0 = não alterna)
	int relogio;		// esteira que alterna: quanto tempo passou desde a última troca
	bool invertido;		// firewall: acende com os botões apertados e apaga quando soltam; ponte: recolhe com eles apertados

}Platform;

Platform platform(int* larguraTela, int* alturaTela, int gridX, int gridY, int quantosX, int quantosY, Platform* pl, ALLEGRO_BITMAP* bitmap);
void platformDraw(Platform* pl, int quantosX, int quantosY);
void platformAtualizarSolid(Platform* pl);	// chamar quando abrir, fechar ou destruir
void platformDrawFrente(Platform* pl);		// parte que fica na frente do jogador
void platformDestaque(Platform* pl);

//Firewall: transforma a área ocupada em lança-chamas + chamas. angulo: 0 direita, 2 baixo, 4 esquerda, 6 cima
void firewallMontar(Platform* pl, int angulo);

//Espinhos: chamar logo depois de criar. angulo: 6 cima, 0 direita, 2 baixo, 4 esquerda
//(para onde as pontas apontam). Deitados (cima/baixo) a fila cresce para o lado; de pé, para baixo
void espinhoMontar(Platform* pl, int angulo);
void firewallChamas(Platform* pl, int* x, int* y, int* largura, int* altura);

//Desenha um pedaço da folha girando em volta do ponto (cx, cy) DO PEDAÇO, que vai parar em (x, y)
void desenharGirado(ALLEGRO_BITMAP* folha, int sx, int sy, int largura, int altura, float cx, float cy, float x, float y, float radianos, int flags);
#endif
