#include "Player.h"
#include "Enemie.h"
#include "Audio.h"
#include "Background.h"
#include "Collision.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>


void plataformCollision(Player* p, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Platform* pl) {

	int playerE = p->x;
	int playerD = p->x + p->largura;
	int playerC = p->y;
	int playerB = p->y + p->altura * 2;
	int playerBAntes = playerB - p->velY;
	int playerCAntes = playerC - p->velY;

	int plataformaEsquerda = pl->x;
	int plataformaDireita = pl->x + pl->largura;
	int plataformaTopo = pl->y;
	int plataformaBaixo = pl->y + pl->altura;

	int larguraTela = 1080;
	int alturaTela = 720;

	//Colisão bordas da tela

	if (playerE < larguraTela && playerD > 0 && playerB > 0 && playerC < alturaTela) {
		if (playerE <= 0 - p->velocidade) {
			p->x = 0;
			p->keyboard.a_pressed = false;
		}
	}

	//Madeira: só o topo segura, e quem vem de baixo atravessa. Os tiros passam pela treliça
	if (pl->tipo == TIPO_MADEIRA) {
		if (p->velY >= 0 && playerD > plataformaEsquerda && playerE < plataformaDireita && playerBAntes <= plataformaTopo && playerB >= plataformaTopo) {
			if (p->velY > 1) tocarSom(somPuloCaida);
			p->y = plataformaTopo - (p->altura * 2);
			p->velY = 0;
			p->standing = true;
		}
		return;
	}

	if (pl->solid == 0) {

		//Quem vem de cima (ou está em pé na plataforma) não é uma batida de lado:
		//sem isso, na ponta de uma plataforma o corpo era empurrado para fora dela
		bool veioDeCima = playerBAntes <= plataformaTopo;

		if (veioDeCima == false && playerE < plataformaDireita && playerD > plataformaEsquerda && playerB > plataformaTopo && playerC < plataformaBaixo) {
			if (playerE >= plataformaDireita - p->velocidade) {
				p->x = plataformaDireita;
			
			}
		}

		if (veioDeCima == false && playerD > plataformaEsquerda && playerE < plataformaDireita && playerB > plataformaTopo && playerC < plataformaBaixo) {
			if (playerD <= plataformaEsquerda + p->velocidade) {
				p->x = plataformaEsquerda - p->largura;
			
			}
		}

		if (playerD > plataformaEsquerda && playerE < plataformaDireita && playerBAntes <= plataformaTopo && playerB >= plataformaTopo) {
			if (p->velY > 1) {
				tocarSom(somPuloCaida);
			}
			p->y = plataformaTopo - (p->altura * 2);
			p->velY = 0;
			p->standing = true;
		}

		if (playerD > plataformaEsquerda && playerE < plataformaDireita && playerCAntes >= plataformaBaixo && playerC <= plataformaBaixo) {
			p->y = plataformaBaixo;
			p->velY = 0;
		}

		for (int i = 0; i < left_quantos; i++) {
			int leftShotE = 0;
			int leftShotD = 0;
			int leftShotC = 0;
			int leftShotB = 0;

			if (left_s[i].leftActive == true && left_s[i].leftUsed == false) {
				leftShotE = left_s[i].leftShotX - 4.5;
				leftShotD = left_s[i].leftShotX + 4.5;
				leftShotC = left_s[i].leftShotY - 4.5;
				leftShotB = left_s[i].leftShotY + 4.5;
			};

			if (leftShotE < plataformaDireita && leftShotD > plataformaEsquerda && leftShotB > plataformaTopo && leftShotC < plataformaBaixo) {
				left_s[i].leftUsed = true;
			}
		}

		for (int i = 0; i < right_quantos; i++) {
			int rightShotE = 0;
			int rightShotD = 0;
			int rightShotC = 0;
			int rightShotB = 0;

			if (right_s[i].rightActive == true && right_s[i].rightUsed == false) {
				rightShotE = right_s[i].rightShotX - 4.5;
				rightShotD = right_s[i].rightShotX + 4.5;
				rightShotC = right_s[i].rightShotY - 4.5;
				rightShotB = right_s[i].rightShotY + 4.5;
			};

			if (rightShotE < plataformaDireita && rightShotD > plataformaEsquerda && rightShotB > plataformaTopo && rightShotC < plataformaBaixo) {
				right_s[i].rightUsed = true;
			}
		}
	}
};
		
void enemieCollision(Player p[], int quantosPlayers, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, int* pa, Enemie* e) {

	int enemieEsquerda = e->x;
	int enemieDireita = e->x + e->largura;
	int enemieTopo = e->y;
	int enemieBaixo = e->y + e->altura;

	//Caixa não machuca nem segura ninguém; quem está em cima de um carregador não conta
	//Inimigo seguindo o jogador ou desligado (olho azul) também não machuca
	bool perigoso = e->tipo != INIMIGO_CAIXA && e->carregado == false && e->mov.seguindo == false && e->inofensivo == false;

	for (int i = 0; i < quantosPlayers; i++) {

		if (p[i].active && p[i].virouBloco == false && p[i].carregado == false && e->tipo != INIMIGO_CAIXA) {	//corpo em forma de bloco não é atingido
			int playerE = p[i].x;
			int playerD = p[i].x + p[i].largura;
			int playerC = p[i].y;
			int playerB = p[i].y + p[i].altura * 2;

			int playerBAntes = playerB - p[i].velY;
			int playerCAntes = playerC - p[i].velY;

			if (e->mudar == 0) {
				if (perigoso && playerD > enemieEsquerda && playerE < enemieDireita && playerB > enemieTopo && playerC < enemieBaixo) {

					//playerMorrer passa para o próximo corpo. Se for o humano,
					//o stage vê o "used" e encerra a fase
					playerMorrer(p, quantosPlayers, i, pa);
				}
			}
			else {

				if (playerE < enemieDireita && playerD > enemieEsquerda && playerB > enemieTopo && playerC < enemieBaixo) {
					if (playerE >= enemieDireita - p[i].velocidade) {
						p[i].x = enemieDireita;
					}
				}

				if (playerD > enemieEsquerda && playerE < enemieDireita && playerB > enemieTopo && playerC < enemieBaixo) {
					if (playerD <= enemieEsquerda + p[i].velocidade) {
						p[i].x = enemieEsquerda - p[i].largura;
					}
				}

				if (playerD > enemieEsquerda && playerE < enemieDireita && playerBAntes <= enemieTopo && playerB >= enemieTopo) {
					if (p[i].velY > 1) {
						tocarSom(somPuloCaida);
					}
					p[i].y = enemieTopo - (p[i].altura * 2);
					p[i].velY = 0;
					p[i].standing = true;
				}
				if (playerD > enemieEsquerda && playerE < enemieDireita && playerCAntes >= enemieBaixo && playerC <= enemieBaixo) {
					p[i].y = enemieBaixo;
					p[i].velY = 0;
				}

			}
		}
	}

	//Os tiros da arma de entidades são tratados só em codigoShotCollision

	for (int i = 0; i < right_quantos; i++) {
		int rightShotE = 0;
		int rightShotD = 0;
		int rightShotC = 0;
		int rightShotB = 0;

		if (right_s[i].rightActive == true && right_s[i].rightUsed == false) {
			rightShotE = right_s[i].rightShotX - 4.5;
			rightShotD = right_s[i].rightShotX + 4.5;
			rightShotC = right_s[i].rightShotY - 4.5;
			rightShotB = right_s[i].rightShotY + 4.5;
		};

		if (rightShotE < enemieDireita && rightShotD > enemieEsquerda && rightShotB > enemieTopo && rightShotC < enemieBaixo) {

			right_s[i].rightUsed = true;
		}

	}
};
	
void enemiePlatformCollision(Platform* pl, Enemie* e) {

	int enemieEsquerda = e->x;
	int enemieDireita = e->x + e->largura;
	int enemieTopo = e->y;
	int enemieBaixo = e->y + e->altura;

	int enemieEsquerdaAntes = enemieEsquerda - e->velocidade;
	int enemieDireitaAntes = enemieDireita - e->velocidade;
	int enemieBaixoAntes = enemieBaixo - e->velY;
	int enemieTopoAntes = enemieTopo - e->velY;

	int plataformaEsquerda = pl->x;
	int plataformaDireita = pl->x + pl->largura;
	int plataformaTopo = pl->y;
	int plataformaBaixo = pl->y + pl->altura;

	int larguraTela = 1080;
	int alturaTela = 720;

	if (enemieEsquerda < larguraTela && enemieDireita > 0 && enemieBaixo > 0 && enemieTopo < alturaTela) {
		if (enemieEsquerda <= 0 - e->velocidade) {
			e->x = 0;
			e->velocidade *= -1;
		}
	}

	if (enemieDireita > 0 && enemieEsquerda < larguraTela && enemieBaixo > 0 && enemieTopo < alturaTela) {
		if (enemieDireita >= larguraTela - e->velocidade) {
			e->x = larguraTela - e->largura;
			e->velocidade *= -1;
		}
	}

	if (pl->tipo == TIPO_MADEIRA) {
		if (e->velY >= 0 && enemieDireita > plataformaEsquerda && enemieEsquerda < plataformaDireita && enemieBaixoAntes <= plataformaTopo && enemieBaixo >= plataformaTopo) {
			e->y = plataformaTopo - e->altura;
			e->velY = 0;
			e->noChao = true;
			if (e->vertical) e->sentidoY = -1;		//drone vertical: bateu embaixo, sobe
		}
		return;
	}

	if (pl->solid == 0) {

		//Mesma ideia dos corpos: quem está em pé ou vem de cima não é uma batida de lado
		//(sem isso o inimigo "bate" na emenda entre dois objetos lado a lado)
		bool veioDeCima = enemieBaixoAntes <= plataformaTopo;

		if (veioDeCima == false && e->velocidade > 0 && enemieDireita >= plataformaEsquerda && enemieDireitaAntes <= plataformaEsquerda && enemieBaixo > plataformaTopo && enemieTopo < plataformaBaixo) {
			e->x = plataformaEsquerda - e->largura;
			e->velocidade *= -1;
		}

		if (veioDeCima == false && e->velocidade < 0 && enemieEsquerda <= plataformaDireita && enemieEsquerdaAntes >= plataformaDireita && enemieBaixo > plataformaTopo && enemieTopo < plataformaBaixo) {
			e->x = plataformaDireita;
			e->velocidade *= -1;
		}

		if (enemieDireita > plataformaEsquerda && enemieEsquerda < plataformaDireita && enemieBaixoAntes <= plataformaTopo && enemieBaixo >= plataformaTopo) {
			e->y = plataformaTopo - e->altura;
			e->velY = 0;
			e->noChao = true;
			if (e->vertical) e->sentidoY = -1;		//drone vertical: bateu embaixo, sobe
		}

		if (enemieDireita > plataformaEsquerda && enemieEsquerda < plataformaDireita && enemieTopoAntes >= plataformaBaixo && enemieTopo <= plataformaBaixo) {
			e->y = plataformaBaixo;
			e->velY = 0;
			if (e->vertical) e->sentidoY = 1;		//bateu em cima, desce
		}
	}
};

//Mesma conta das suas colisões: o tiro é um quadrado de 9 x 9
static bool tiroTocou(int shotX, int shotY, int x, int y, int largura, int altura) {
	return shotX - 4.5 < x + largura && shotX + 4.5 > x && shotY + 4.5 > y && shotY - 4.5 < y + altura;
}

//Verifica quais tiros acertaram algo programável.
//Precisa ser chamada ANTES das outras colisões, que também "gastam" o tiro.
void codigoShotCollision(Cenario* c, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Codigo* codigoEntidades, Codigo* codigoBlocos) {

	Player* p = c->jogador;
	int quantosPlayers = c->quantosPlayers;

	//Descobre qual corpo está atirando

	Player* atirador = &p[0];

	for (int j = 0; j < quantosPlayers; j++) {
		if (p[j].active && p[j].inUse) atirador = &p[j];
	}

	//Área de interferência: o tiro que entra nela se perde

	for (int j = 0; j < c->quantasPlataformas; j++) {
		Platform* z = c->plataformas[j];
		if (z->tipo != TIPO_BLOQUEIO) continue;

		for (int i = 0; i < left_quantos; i++) {
			if (left_s[i].leftActive && tiroTocou(left_s[i].leftShotX, left_s[i].leftShotY, z->x, z->y, z->largura, z->altura)) left_s[i].leftUsed = true;
		}
		for (int i = 0; i < right_quantos; i++) {
			if (right_s[i].rightActive && tiroTocou(right_s[i].rightShotX, right_s[i].rightShotY, z->x, z->y, z->largura, z->altura)) right_s[i].rightUsed = true;
		}
	}

	//Arma de entidades: inimigos e corpos abandonados

	for (int i = 0; i < left_quantos; i++) {
		if (left_s[i].leftActive == false || left_s[i].leftUsed == true) continue;

		for (int j = 0; j < c->quantosInimigos; j++) {
			Enemie* e = c->inimigos[j];

			if (e->carregado == true || e->tipo == INIMIGO_CAIXA) continue;

			if (tiroTocou(left_s[i].leftShotX, left_s[i].leftShotY, e->x, e->y, e->largura, e->altura)) {
				left_s[i].leftUsed = true;
				if (codigoEntidades->quantos > 0 && e->bloqueado == false) {
					//começando com Seguir, a sentinela vira replicadora em vez de rodar o código
					if (e->tipo == INIMIGO_SENTINELA && e->mudar == 0 && codigoComecaComSeguir(codigoEntidades)) sentinelaReceber(e, codigoEntidades);
					else execucaoIniciar(&e->exec, codigoEntidades);
				}
				break;
			}
		}

		if (left_s[i].leftUsed == true) continue;

		//quantosPlayers - 1: o último é o humano, que não pode ser programado
		for (int j = 0; j < quantosPlayers - 1; j++) {
			if (p[j].active == false || p[j].inUse == true || p[j].virouBloco == true || p[j].carregado == true) continue;

			//Um corpo "misturado" com quem atira é ignorado: sem isso, logo depois do T
			//o tiro bateria sem querer no corpo antigo, que fica no mesmo lugar
			if (retangulosSeTocam(p[j].x, p[j].y, p[j].largura, p[j].altura * 2, atirador->x, atirador->y, atirador->largura, atirador->altura * 2)) continue;

			if (tiroTocou(left_s[i].leftShotX, left_s[i].leftShotY, p[j].x, p[j].y, p[j].largura, p[j].altura * 2)) {
				left_s[i].leftUsed = true;

				if (codigoEntidades->quantos > 0) execucaoIniciar(&p[j].exec, codigoEntidades);
				break;
			}
		}
	}

	//Arma de blocos: plataformas e objetos programáveis

	for (int i = 0; i < right_quantos; i++) {
		if (right_s[i].rightActive == false || right_s[i].rightUsed == true) continue;

		for (int j = 0; j < c->quantasPlataformas; j++) {
			Platform* pl = c->plataformas[j];

			if (pl->programavel == true && pl->destruido == false &&
				tiroTocou(right_s[i].rightShotX, right_s[i].rightShotY, pl->x, pl->y, pl->largura, pl->altura)) {

				right_s[i].rightUsed = true;
				if (codigoBlocos->quantos > 0) execucaoIniciar(&pl->exec, codigoBlocos);
				break;
			}
		}

		if (right_s[i].rightUsed == true) continue;

		//Sentinela replicadora: aceita a arma de blocos (Girar), como o canhão
		for (int j = 0; j < c->quantosInimigos; j++) {
			Enemie* e = c->inimigos[j];

			if (e->replicador == true && e->mudar == 0 && e->bloqueado == false &&
				tiroTocou(right_s[i].rightShotX, right_s[i].rightShotY, e->x, e->y, e->largura, e->altura)) {

				right_s[i].rightUsed = true;
				if (codigoBlocos->quantos > 0) execucaoIniciar(&e->exec, codigoBlocos);
				break;
			}
		}

	}
};

//Cria uma "plataforma invisível" no lugar de um corpo transformado em bloco,
//para reaproveitar plataformCollision e enemiePlatformCollision
Platform corpoBloco(Player* p) {
	Platform b = { 0 };

	b.x = p->x;
	b.y = p->y;
	b.largura = 36;
	b.altura = p->altura * 2;
	b.solid = 0;

	return b;
};

//O mesmo para um inimigo em forma de bloco
Platform corpoInimigo(Enemie* e) {
	Platform b = { 0 };

	b.x = e->x;
	b.y = e->y;
	b.largura = e->largura;
	b.altura = e->altura;
	b.solid = 0;

	return b;
};
