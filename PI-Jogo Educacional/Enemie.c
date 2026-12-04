#include "Enemie.h"
#include "Objetos.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <string.h>
#include <math.h>
#include "Background.h"


void enemie(int* larguraTela, int* alturaTela, int tipo, int gridX, int gridY, Enemie* e, ALLEGRO_BITMAP* bitmap) {
	int quadradoX = (*larguraTela / 90) * 3;
	int quadradoY = (*alturaTela / 60) * 3;

	//Tamanho de cada tipo, em quadrados da grid:      patrulha drone blindado carregador sentinela caixa
	static const int quantosX[] = { 1, 2, 2, 1, 1, 1 };
	static const int quantosY[] = { 1, 1, 2, 2, 2, 1 };

	memset(e, 0, sizeof(*e));

	e->tipo = tipo;
	e->x = quadradoX * gridX - quadradoX;
	e->y = quadradoY * gridY - quadradoY;
	e->inicioX = e->x;
	e->inicioY = e->y;
	e->largura = quadradoX * quantosX[tipo];
	e->altura = quadradoY * quantosY[tipo];
	e->inimigo = bitmap;

	e->passo = 4.5;                         //a velocidade do seu inimigo
	if (tipo == INIMIGO_DRONE) e->passo = 3;
	if (tipo == INIMIGO_BLINDADO || tipo == INIMIGO_CARREGADOR) e->passo = 2;
	if (tipo == INIMIGO_SENTINELA) e->passo = 2;    //ela não anda: o sinal diz para onde atira

	e->velocidade = e->passo;
	e->parado = tipo == INIMIGO_SENTINELA || tipo == INIMIGO_CAIXA;
	if (tipo == INIMIGO_CAIXA) e->velocidade = 0;

	execucaoReiniciar(&e->exec);
};

void enemieMove(Enemie* e, ALLEGRO_EVENT event) {

	if (event.type == ALLEGRO_EVENT_TIMER) {
		e->quadro = (e->quadro + 1) % 24;       //relógio das animações

		if (e->mudar == 0 && e->carregado == false) {
			bool voa = e->tipo == INIMIGO_DRONE;

			if (voa) e->velY = 0;		//o drone não tem gravidade

			//Pulo, caminhada ou seguir pedidos pelo programa (4 pixels por vez)
			if (e->mov.pulando == true || e->mov.restante > 0 || e->mov.seguindo == true) {

				int passo = 4;
				if (e->mov.restante > 0 && e->mov.restante < passo) passo = e->mov.restante;

				//a colisão usa o sinal da velocidade para saber o lado da batida
				if (e->mov.movX > 0) e->velocidade = 4.5;
				if (e->mov.movX < 0) e->velocidade = -4.5;

				e->x += e->mov.movX * passo;
				if (voa) e->velY = e->mov.movY * passo;		//só o drone sobe e desce

				if (e->mov.restante > 0) e->mov.restante -= passo;
			}
			else if (e->parado == false && voa && e->vertical) {     //drone vertical: sobe e desce
				e->velocidade = 0;
				e->velY = e->sentidoY * e->passo;
			}
			else if (e->parado == false) {
				e->velocidade = e->velocidade < 0 ? -e->passo : e->passo;
				e->x += e->velocidade;      //a sua patrulha
			}

			if (voa == false) e->velY += 1;

			e->y += e->velY;

			//drone vertical: as bordas de cima e de baixo da tela também o fazem voltar
			if (e->vertical && e->y <= 0) {
				e->y = 0;
				e->sentidoY = 1;
			}
			if (e->vertical && e->y + e->altura >= 720) {
				e->y = 720 - e->altura;
				e->sentidoY = -1;
			}
		}
	}

};

//Na folha, a cor mostra o estado: vermelho = perigoso, verde = plataforma, azul = inofensivo
void enemieDraw(Enemie* e) {

	enum { PERIGOSO, PLATAFORMA, INOFENSIVO };

	int estado = PERIGOSO;
	if (e->mov.seguindo == true || e->inofensivo == true) estado = INOFENSIVO;      //seguindo o jogador ou desligado não machuca
	if (e->mudar != 0) estado = PLATAFORMA;

	if (e->tipo == INIMIGO_PATRULHA) {

		int x = 111;        //plataforma

		if (estado != PLATAFORMA) {
			bool andando = e->parado == false || e->mov.restante > 0 || e->mov.seguindo == true || e->mov.pulando == true;
			int quadro = andando ? (e->quadro / 4) % 3 : 0;

			x = (estado == PERIGOSO ? 0 : 148) + quadro * 37;
		}
		al_draw_bitmap_region(e->inimigo, x, 0, 36, 36, e->x, e->y, 0);
	}
	if (e->tipo == INIMIGO_DRONE) {     //a hélice gira em todos os estados
		al_draw_bitmap_region(e->inimigo, ((e->quadro / 2) % 3) * 73, 37 + estado * 37, 72, 36, e->x, e->y, 0);
	}
	if (e->tipo == INIMIGO_BLINDADO) {
		al_draw_bitmap_region(e->inimigo, estado * 73, 148, 72, 72, e->x, e->y, 0);
	}
	if (e->tipo == INIMIGO_CARREGADOR) {    //pares: sem carga e com carga. O olho olha para onde anda
		bool carregando = e->cargaPlayer != 0 || e->cargaInimigo != 0;

		al_draw_bitmap_region(e->inimigo, estado * 74 + (carregando ? 37 : 0), 221, 36, 72, e->x, e->y,
			e->velocidade < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0);
	}
	if (e->tipo == INIMIGO_SENTINELA) {
		al_draw_bitmap_region(e->inimigo, estado * 37, 294, 36, 72, e->x, e->y, 0);

		//A arma gira em volta do ponto (4, 4) dela, no meio da largura e em y + BRACO_SENTINELA_Y.
		//Apontando para a esquerda, é virada para não ficar de cabeça para baixo
		desenharGirado(e->inimigo, 111, 294, 23, 8, 4, 4, e->x + e->largura / 2, e->y + BRACO_SENTINELA_Y, e->mira,
			cosf(e->mira) < 0 ? ALLEGRO_FLIP_VERTICAL : 0);
	}
	if (e->tipo == INIMIGO_CAIXA) {
		al_draw_bitmap_region(e->inimigo, 0, 367, 36, 36, e->x, e->y, 0);
	}
};

//Comandos do inimigo em forma de bloco: ele se comporta como uma plataforma.
//Mover é da arma de blocos e Andar é da arma de entidades: aqui os dois fazem o mesmo
//Em bloco o inimigo não anda: só a plataforma móvel anda
static void enemieBlocoCodigo(Enemie* e, Bloco* b) {

	if (b != 0 && e->exec.emAcao == false) {
		if (b->comando != COMANDO_PARAR) execucaoAvisar(&e->exec, AVISO_IMPOSSIVEL);
		execucaoProximo(&e->exec);
	}
	e->velY = 0;
}

// Executa o programa que o tiro colocou no inimigo
void enemieCodigo(Enemie* e, Cenario* c, int alvoX, ALLEGRO_EVENT event) {

	if (event.type != ALLEGRO_EVENT_TIMER) return;
	if (e->carregado == true) return;

	if (e->mov.pulando == true && e->noChao == true) {	//o pulo acabou
		e->mov.pulando = false;
		e->mov.movX = 0;
	}

	bool patrulhando = e->parado == false && e->mov.restante <= 0 && e->mov.seguindo == false;

	//Sensores usados pelo se e pelo enquanto

	int dirX = 0;
	int dirY = 0;

	if (e->mudar == 0) {

		if (e->mov.pulando == true || e->mov.restante > 0 || e->mov.seguindo == true) dirX = e->mov.movX;
		else if (patrulhando == true && e->vertical == false) dirX = e->velocidade > 0 ? 1 : -1;

		if (e->velY < 0) dirY = -1;
		if (e->velY > 1) dirY = 1;
		if (e->tipo == INIMIGO_SENTINELA) dirX = 0;
	}
	else if (e->mov.restante > 0) {     //em bloco: só anda quando um programa manda
		dirX = e->mov.movX;
		dirY = e->mov.movY;
	}

	//Para que lado o sensor "caminho livre" olha
	int olharX = e->velocidade >= 0 ? 1 : -1;
	int olharY = 0;

	if (e->vertical && patrulhando) {		//drone vertical olha para onde está indo
		olharX = 0;
		olharY = e->sentidoY;
	}

	if (e->mudar != 0 && (e->mov.ultimoX != 0 || e->mov.ultimoY != 0)) {
		olharX = e->mov.ultimoX;
		olharY = e->mov.ultimoY;
	}

	bool sensores[SENSOR_TOTAL];
	sensoresPreencher(sensores, dirX == 0 && dirY == 0, dirX, dirY, true, false,
		caminhoLivre(c, e->x, e->y, e->largura, e->altura, olharX, olharY, 0, e));
	sensores[SENSOR_EH_DRONE] = e->tipo == INIMIGO_DRONE;
	sensores[SENSOR_EH_CARREGADOR] = e->tipo == INIMIGO_CARREGADOR;
	sensores[SENSOR_SOBRE_BOTAO] = cenarioSobreBotao(c, e->x, e->y, e->largura, e->altura);
	sensores[SENSOR_CARREGANDO] = e->cargaPlayer != 0 || e->cargaInimigo != 0;

	Bloco* b = execucaoPasso(&e->exec, sensores);

	if (e->exec.interrompeu == true) e->mov.restante = 0;

	if (e->mudar != 0) {
		enemieBlocoCodigo(e, b);
		return;
	}

	if (b != 0 && e->exec.emAcao == false) {	//começando um comando

		if (b->comando == COMANDO_TRANSFORMAR) {
			cenarioLargar(e);           // se estava carregando algo, solta
			e->mudar = 1;               // o mesmo "mudar" que o seu jogo já usava
			e->velY = 0;
			e->exec.rodando = false;
			e->exec.tempoAviso = 0;
			memset(&e->mov, 0, sizeof(e->mov));
			return;
		}
		else if (b->comando == COMANDO_ANDAR && e->tipo != INIMIGO_SENTINELA &&
			(e->tipo == INIMIGO_DRONE || b->direcao == DIRECAO_DIREITA || b->direcao == DIRECAO_ESQUERDA)) {

			int movX = 0;
			int movY = 0;
			if (b->direcao == DIRECAO_DIREITA) movX = 1;
			if (b->direcao == DIRECAO_ESQUERDA) movX = -1;
			if (b->direcao == DIRECAO_CIMA) movY = -1;		//só o drone chega aqui
			if (b->direcao == DIRECAO_BAIXO) movY = 1;

			movimentoComecar(&e->mov, movX, movY, b->valor * 36, e->x, e->y);
			if (movX != 0) e->velocidade = movX * 4.5;
			e->parado = true;		//depois de andar, fica parado
			e->exec.emAcao = true;
		}
		else if (b->comando == COMANDO_PULAR && e->tipo != INIMIGO_SENTINELA && e->tipo != INIMIGO_DRONE) {

			if (e->noChao == true) {
				e->velY = -16;
				e->noChao = false;
				e->mov.pulando = true;
				e->mov.seguindo = false;
				e->mov.restante = 0;
				e->mov.movX = 0;
				if (b->direcao == DIRECAO_DIREITA) e->mov.movX = 1;
				if (b->direcao == DIRECAO_ESQUERDA) e->mov.movX = -1;
				e->exec.emAcao = true;
			}
		}
		else if (b->comando == COMANDO_PARAR) {

			e->parado = true;
			e->mov.restante = 0;
			e->mov.movX = 0;
			e->mov.seguindo = false;
			execucaoProximo(&e->exec);
		}
		else if (b->comando == COMANDO_INVERTER) {

			if (patrulhando == true) {		//na patrulha: só troca o lado
				if (e->vertical) e->sentidoY *= -1;
				e->velocidade *= -1;
				execucaoProximo(&e->exec);
			}
			else if (movimentoInverter(&e->mov, e->x, e->y)) {	//volta de onde veio
				if (e->mov.movX != 0) e->velocidade = e->mov.movX * 4.5;
				e->parado = true;
				e->exec.emAcao = true;
			}
			else {
				e->velocidade *= -1;
				execucaoProximo(&e->exec);
			}
		}
		else if (b->comando == COMANDO_CARREGAR && cenarioCarregar(c, e)) {

			e->parado = true;
			e->mov.restante = 0;
			e->mov.movX = 0;
			e->mov.seguindo = false;
			execucaoProximo(&e->exec);
		}
		else if (b->comando == COMANDO_SOLTAR && cenarioSoltar(c, e)) {

			e->parado = true;		//senão andaria por cima do que acabou de soltar
			e->mov.restante = 0;
			e->mov.movX = 0;
			e->mov.seguindo = false;
			execucaoProximo(&e->exec);
		}
		else if (b->comando == COMANDO_GIRAR && e->replicador) {     //replicadora: gira como o canhão, 45 graus
			e->anguloArma = (e->anguloArma + b->valor) % 8;
			execucaoProximo(&e->exec);
		}
		else if (b->comando == COMANDO_SEGUIR) {        //a sentinela só segue com a mira

			e->mov.seguindo = true;
			e->mov.restante = 0;
			e->mov.movX = 0;
			e->parado = true;
			execucaoProximo(&e->exec);
		}
		else {
			execucaoAvisar(&e->exec, AVISO_IMPOSSIVEL);
			execucaoProximo(&e->exec);
		}
	}
	else if (b != 0 && e->mov.restante <= 0 && e->mov.pulando == false) {
		execucaoProximo(&e->exec);		// o comando terminou
	}

	//Seguindo: vira para o lado do jogador
	if (e->mov.seguindo == true && e->mov.pulando == false && e->mov.restante <= 0) {
		e->mov.movX = 0;
		e->mov.movY = 0;
		if (e->tipo != INIMIGO_SENTINELA) {
			if (alvoX - e->x > 4) e->mov.movX = 1;
			if (alvoX - e->x < -4) e->mov.movX = -1;
		}
	}
};

//Borda da cor da arma de entidades (aparece com a tecla F).
//A sentinela replicadora ganha também a borda laranja: aceita a arma de blocos (Girar)
void enemieDestaque(Enemie* e) {
	ALLEGRO_COLOR cor = e->bloqueado ? al_map_rgb(250, 220, 40) : al_map_rgb(0, 200, 230);
	al_draw_rectangle(e->x - 3, e->y - 3, e->x + e->largura + 3, e->y + e->altura + 3, cor, 3);

	if (e->replicador == true && e->bloqueado == false) {
		al_draw_rectangle(e->x - 7, e->y - 7, e->x + e->largura + 7, e->y + e->altura + 7, al_map_rgb(255, 150, 30), 3);
	}
};

//Sentinela que recebe um código começando com Seguir vira replicadora: na primeira vez o braço
//vai para a direita; depois só muda com Girar (arma de blocos). Meio segundo depois ela atira
//uma vez, para onde o braço aponta, um tiro que leva o mesmo código (com o Seguir)
void sentinelaReceber(Enemie* e, Codigo* codigo) {

	if (e->replicador == false) {
		e->replicador = true;
		e->anguloArma = 0;
	}
	e->copia = *codigo;
	e->disparo = TICKS_POR_SEGUNDO / 2;
	e->mov.seguindo = false;
	execucaoReiniciar(&e->exec);
}
