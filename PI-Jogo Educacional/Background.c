#include "Background.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <string.h>

void background(int* larguraTela, int* alturaTela) {

	int y = *alturaTela / 60;
	int yInicial = *alturaTela / 60;
	int x = *larguraTela / 90;
	int xInicial = *larguraTela / 90;

	for (int i = 0; i < 90; i++) {
		al_draw_rectangle(1, 1, *larguraTela, *alturaTela, al_map_rgb(255, 255, 255), 1);
		al_draw_line(0, *alturaTela - y, *larguraTela, *alturaTela - y, al_map_rgb(255, 255, 255), 1);
		al_draw_line(*larguraTela - x, 0, *larguraTela - x, *alturaTela, al_map_rgb(255, 255, 255), 1);
		
		y += yInicial;
		x += xInicial;
	}
};

Platform platform(int* larguraTela, int* alturaTela, int gridX, int gridY, int quantosX, int quantosY, Platform* pl, ALLEGRO_BITMAP* bitmap) {
	int xInicial = *larguraTela / 90;
	int yInicial = *alturaTela / 60;

	pl->bloco = bitmap;

	// Toda plataforma começa sem ser programável
	pl->programavel = false;
	execucaoReiniciar(&pl->exec);
	memset(&pl->mov, 0, sizeof(pl->mov));

	// Estado inicial dos objetos da etapa 5
	pl->angulo = 0;
	pl->sentido = 1;
	pl->ligado = false;
	pl->aberto = false;
	pl->pressionado = false;
	pl->destruido = false;
	pl->tempo = 0;
	pl->bateria = 0;
	pl->ligacao = 0;
	pl->quantasLigacoes = 0;
	pl->vaiEVem = false;
	pl->limiteMin = 0;
	pl->limiteMax = 0;
	pl->ladoPonte = 1;
	pl->ladoPonteY = 0;
	pl->larguraMaxima = 0;
	pl->andouX = 0;
	pl->comprimento = 0;
	pl->quadro = 0;
	pl->abertura = 0;
	pl->periodo = 0;
	pl->relogio = 0;
	pl->invertido = false;

	for (int i = 0; i < quantosY; i++) {
		for (int j = 0; j < quantosX; j++) {

			if (i == 0 && j == 0) {
				pl->x = (xInicial * 3) * (gridX + j) - (xInicial * 3);
				pl->y = (yInicial * 3) * (gridY + i) - (yInicial * 3);
			}

			if (i == quantosY - 1 && j == quantosX - 1) {
				pl->largura = (xInicial * 3) * (gridX + j) - pl->x;
				pl->altura = (yInicial * 3) * (gridY + i) - pl->y;
			}
		}
	}

	if (pl->tipo == 0) { //Bloco de grama
		pl->solid = 0;
	}
	if (pl->tipo == 1) { 
		pl->solid = 1;
	}
	if (pl->tipo == 2) { //Plataforma de madeira
		pl->solid = 0;
	}
	if (pl->tipo == 3) {
		pl->solid = 0;
	}
	if (pl->tipo == 4) { //Plataforma de renascimento
		pl->solid = 0;

		pl->largura = (xInicial * 3) * (gridX + 2) - pl->x;
		pl->altura = (yInicial * 3) * gridY - pl->y;
	}
	//Objetos cujo desenho não ocupa o quadrado inteiro: a colisão acompanha o desenho
	if (pl->tipo == TIPO_VENTILADOR) {		//18 de altura, apoiado no fundo
		pl->y += pl->altura - 18;
		pl->altura = 18;
	}
	if (pl->tipo == TIPO_PONTE) pl->altura = 18;		//a parte que se anda
	if (pl->tipo == TIPO_PORTA_TEMPO) {		//54 x 108, no meio e apoiada no fundo
		pl->x += (pl->largura - 54) / 2;
		pl->largura = 54;
		pl->y += pl->altura - 108;
		pl->altura = 108;
	}
	if (pl->tipo == TIPO_RECEPTOR) {		//placa de 36 x 15 apoiada no fundo do quadrado
		pl->y += pl->altura - 15;
		pl->altura = 15;
	}

	if (pl->tipo >= TIPO_BOTAO) {	//objetos da etapa 5: botão e teleporte são atravessados
		platformAtualizarSolid(pl);
	}

	return *pl;
};

static void objetoDraw(Platform* pl);	//objetos da etapa 5 (mais abaixo)
static void espinhoDraw(Platform* pl);

void platformDraw(Platform* pl, int quantosX, int quantosY) {

	if (pl->tipo == 0) {
		for (int i = 0; i < quantosY; i++) {
			for (int j = 0; j < quantosX; j++) {

				int imagemX = pl->x + j * 36;
				int imagemY = pl->y + i * 36;

				if (i == 0 && j == 0) al_draw_bitmap_region(pl->bloco, 0, 0, 36, 36, imagemX, imagemY, 0);
				else if (i == 0 && j == quantosX - 1) al_draw_bitmap_region(pl->bloco, 0, 0, 36, 36, imagemX, imagemY, ALLEGRO_FLIP_HORIZONTAL);
				else if (i == 0) al_draw_bitmap_region(pl->bloco, 36, 0, 36, 36, imagemX, imagemY, 0);
				else al_draw_bitmap_region(pl->bloco, 72, 0, 36, 36, imagemX, imagemY, 0);

			}
		}
	}
	if (pl->tipo == 1) {
		al_draw_filled_rectangle(pl->x, pl->y, pl->x + pl->largura, pl->y + pl->altura, al_map_rgb(0, 255, 255));
		
	}
	if (pl->tipo == 2) {
		for (int i = 0; i < quantosY; i++) {
			for (int j = 0; j < quantosX; j++) {

				int imagemX = pl->x + j * 36;
				int imagemY = pl->y + i * 36;

				if (i == 0 && j == 0) al_draw_bitmap_region(pl->bloco, 0, 36, 36, 36, imagemX, imagemY, 0);
				else if (i == 0 && j == quantosX - 1) al_draw_bitmap_region(pl->bloco, 0, 36, 36, 36, imagemX, imagemY, ALLEGRO_FLIP_HORIZONTAL);
				else if (i == 0) al_draw_bitmap_region(pl->bloco, 36, 36, 36, 36, imagemX, imagemY, 0);
				else if (j == 0) al_draw_bitmap_region(pl->bloco, 72, 36, 36, 36, imagemX, imagemY, 0);
				else if (j == quantosX - 1) al_draw_bitmap_region(pl->bloco, 72, 36, 36, 36, imagemX, imagemY, ALLEGRO_FLIP_HORIZONTAL);
				else al_draw_bitmap_region(pl->bloco, 108, 36, 36, 36, imagemX, imagemY, 0);

			}
		}
		
	}
	if (pl->tipo == 3) {
		al_draw_bitmap_region(pl->bloco, 0, 0, 1080, 720, pl->x, pl->y, 0);
	}
	if (pl->tipo == 4) {
		al_draw_bitmap_region(pl->bloco, 0, 72, 108, 36, pl->x, pl->y, 0);
	}
	if (pl->tipo >= TIPO_BOTAO) {
		objetoDraw(pl);
	}
};

//Lembrando: solid == 0 colide; solid == 1 é atravessado
void platformAtualizarSolid(Platform* pl) {

	pl->solid = 0;

	if (pl->tipo == TIPO_BOTAO || pl->tipo == TIPO_TELEPORTE || pl->tipo == TIPO_BLOQUEIO || pl->tipo == TIPO_PLACA ||
		pl->tipo == TIPO_FABRICA) pl->solid = 1;
	//no firewall o sólido é só o lança-chamas, ligado ou não
	if (pl->tipo == TIPO_PORTA_TEMPO && pl->aberto == true) pl->solid = 1;
	if (pl->destruido == true) pl->solid = 1;
};

void desenharGirado(ALLEGRO_BITMAP* folha, int sx, int sy, int largura, int altura, float cx, float cy, float x, float y, float radianos, int flags) {

	al_draw_tinted_scaled_rotated_bitmap_region(folha, sx, sy, largura, altura, al_map_rgb(255, 255, 255),
		cx, cy, x, y, 1, 1, radianos, flags);
}

//--------------------------------------------------
//  Firewall
//--------------------------------------------------

//Antes de chamar, o objeto ocupa a área inteira na grid (lança-chamas + chamas)
//Os espinhos ocupam só a faixa de 15 pixels encostada na base (o lado contrário às pontas)
void espinhoMontar(Platform* pl, int angulo) {

	pl->angulo = angulo;

	if (angulo == 6) {			//pontas para cima: base no fundo do quadrado
		pl->y += pl->altura - 15;
		pl->altura = 15;
	}
	else if (angulo == 2) pl->altura = 15;		//para baixo: base no teto do quadrado
	else if (angulo == 0) pl->largura = 15;		//para a direita: base na esquerda
	else {										//para a esquerda: base na direita
		pl->x += pl->largura - 15;
		pl->largura = 15;
	}
}

//Um desenho por quadrado, girando o sprite (pontas para cima) em volta do centro do quadrado
static void espinhoDraw(Platform* pl) {

	bool deitado = pl->angulo == 2 || pl->angulo == 6;
	int quantos = deitado ? pl->largura / 36 : pl->altura / 36;

	//canto do primeiro quadrado, antes de espinhoMontar encolher a área
	int x = pl->x;
	int y = pl->y;
	if (pl->angulo == 6) y -= 21;
	if (pl->angulo == 4) x -= 21;

	for (int k = 0; k < quantos; k++) {
		int qx = deitado ? x + k * 36 : x;
		int qy = deitado ? y : y + k * 36;

		//o centro do quadrado fica 3 pixels acima do sprite quando ele está no fundo
		desenharGirado(pl->bloco, 220, 201, 36, 15, 18, -3, qx + 18, qy + 18, (pl->angulo - 6) * ALLEGRO_PI / 4, 0);
	}
}

void firewallMontar(Platform* pl, int angulo) {

	pl->angulo = angulo;

	if (angulo == 6 || angulo == 2) {		//para cima ou para baixo
		pl->comprimento = pl->altura - ESPESSURA_LANCA;
		if (angulo == 6) pl->y += pl->comprimento;		//o lança-chamas fica embaixo
		pl->altura = ESPESSURA_LANCA;
	}
	else {
		pl->comprimento = pl->largura - ESPESSURA_LANCA;
		if (angulo == 4) pl->x += pl->comprimento;		//para a esquerda: fica na direita
		pl->largura = ESPESSURA_LANCA;
	}
}

//Retângulo das chamas. Elas têm 32 de largura: ficam 2 pixels para dentro do lança-chamas
void firewallChamas(Platform* pl, int* x, int* y, int* largura, int* altura) {

	if (pl->angulo == 6 || pl->angulo == 2) {
		*x = pl->x + 2;
		*largura = pl->largura - 4;
		*y = pl->angulo == 6 ? pl->y - pl->comprimento : pl->y + pl->altura;
		*altura = pl->comprimento;
	}
	else {
		*y = pl->y + 2;
		*altura = pl->altura - 4;
		*x = pl->angulo == 4 ? pl->x - pl->comprimento : pl->x + pl->largura;
		*largura = pl->comprimento;
	}
}

//Os sprites apontam para cima; o desenho gira conforme a direção
static void firewallDraw(Platform* pl) {

	float giro = (pl->angulo - 6) * ALLEGRO_PI / 4;

	int dx = pl->angulo == 0 ? 1 : (pl->angulo == 4 ? -1 : 0);
	int dy = pl->angulo == 2 ? 1 : (pl->angulo == 6 ? -1 : 0);

	float cx = pl->x + pl->largura / 2.0f;
	float cy = pl->y + pl->altura / 2.0f;

	if (pl->aberto == false) {		//aberto = desligado

		//boca do lança-chamas: daqui saem as chamas
		float bocaX = cx + dx * ESPESSURA_LANCA / 2;
		float bocaY = cy + dy * ESPESSURA_LANCA / 2;

		//parede: repete quantas vezes precisar (o último pedaço é cortado)
		int fimParede = pl->comprimento - 36;

		for (int d = 0; d < fimParede; d += 36) {
			int pedaco = fimParede - d < 36 ? fimParede - d : 36;

			desenharGirado(pl->bloco, 38, 144, 32, pedaco, 16, pedaco / 2.0f,
				bocaX + dx * (d + pedaco / 2.0f), bocaY + dy * (d + pedaco / 2.0f), giro, 0);
		}

		//ponta, na parte mais distante
		int ponta = pl->comprimento < 36 ? pl->comprimento : 36;

		desenharGirado(pl->bloco, 72, 144, 36, ponta, 18, ponta / 2.0f,
			bocaX + dx * (pl->comprimento - ponta / 2.0f), bocaY + dy * (pl->comprimento - ponta / 2.0f), giro, 0);
	}

	desenharGirado(pl->bloco, 0, 164, 36, ESPESSURA_LANCA, 18, ESPESSURA_LANCA / 2.0f, cx, cy, giro, 0);
}

//--------------------------------------------------
//  Ponte: base + partes centrais + ponta
//--------------------------------------------------

//Pedaço da ponte (largura x 18 na folha) girado 90 graus: ocupa 18 x largura a partir de (x, y)
static void pedacoEmPe(Platform* pl, int sx, int largura, int x, int y, int flags) {
	al_draw_tinted_scaled_rotated_bitmap_region(pl->bloco, sx, 216, largura, 18, al_map_rgb(255, 255, 255),
		largura / 2.0f, 9, x + 9, y + largura / 2.0f, 1, 1, ALLEGRO_PI / 2, flags);
}

//Ponte em pé: a base fica parada e a ponte cresce para baixo (ladoPonteY 1) ou para cima (-1)
static void ponteEmPeDraw(Platform* pl) {

	int espelho = pl->ladoPonteY < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0;
	int extensao = pl->altura - 36;

	if (extensao > 0) {

		int ponta = extensao < 36 ? extensao : 36;
		int meio = extensao - ponta;

		for (int d = 0; d < meio; d += 36) {
			int pedaco = meio - d < 36 ? meio - d : 36;
			int y = pl->ladoPonteY > 0 ? pl->y + 36 + d : pl->y + pl->altura - 36 - d - pedaco;

			pedacoEmPe(pl, 36, pedaco, pl->x, y, espelho);
		}

		int yPonta = pl->ladoPonteY > 0 ? pl->y + pl->altura - ponta : pl->y;

		pedacoEmPe(pl, 72 + 36 - ponta, ponta, pl->x, yPonta, espelho);
	}

	int yBase = pl->ladoPonteY > 0 ? pl->y : pl->y + pl->altura - 36;

	al_draw_bitmap_region(pl->bloco, 0, 216, 36, 36, pl->x - 9, yBase, 0);		//a parte que colide tem 18 de largura, no meio
}

static void ponteDraw(Platform* pl) {

	if (pl->ladoPonteY != 0) {
		ponteEmPeDraw(pl);
		return;
	}

	int espelho = pl->ladoPonte < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0;
	int extensao = pl->largura - 36;		//quanto passa da base

	if (extensao > 0) {

		int ponta = extensao < 36 ? extensao : 36;
		int meio = extensao - ponta;

		for (int d = 0; d < meio; d += 36) {
			int pedaco = meio - d < 36 ? meio - d : 36;
			int x = pl->ladoPonte > 0 ? pl->x + 36 + d : pl->x + pl->largura - 36 - d - pedaco;

			al_draw_bitmap_region(pl->bloco, 36, 216, pedaco, 18, x, pl->y, espelho);
		}

		//enquanto estica, aparece primeiro o final da ponta
		int xPonta = pl->ladoPonte > 0 ? pl->x + pl->largura - ponta : pl->x;

		al_draw_bitmap_region(pl->bloco, 72 + 36 - ponta, 216, ponta, 18, xPonta, pl->y, espelho);
	}

	int xBase = pl->ladoPonte > 0 ? pl->x : pl->x + pl->largura - 36;

	al_draw_bitmap_region(pl->bloco, 0, 216, 36, 36, xBase, pl->y, espelho);
}

//--------------------------------------------------
//  Desenho dos objetos (parte que fica atrás do jogador)
//--------------------------------------------------

static void objetoDraw(Platform* pl) {

	if (pl->destruido == true) return;

	ALLEGRO_BITMAP* folha = pl->bloco;
	float cx = pl->x + pl->largura / 2.0f;
	float cy = pl->y + pl->altura / 2.0f;

	int quantos = pl->largura / 36;		//quantos quadrados de largura

	if (pl->tipo == TIPO_BOTAO) {		//apoiado no fundo do quadrado
		if (pl->pressionado == true) al_draw_bitmap_region(folha, 36, 136, 36, 8, pl->x, pl->y + pl->altura - 8, 0);
		else al_draw_bitmap_region(folha, 0, 129, 36, 15, pl->x, pl->y + pl->altura - 15, 0);
	}
	if (pl->tipo == TIPO_ESPINHO) espinhoDraw(pl);
	if (pl->tipo == TIPO_FIREWALL) firewallDraw(pl);

	if (pl->tipo == TIPO_BARREIRA) {	//empilha quantas precisar, 3 pixels para dentro
		for (int i = 0; i < pl->altura / 36; i++) {
			for (int j = 0; j < quantos; j++) {
				al_draw_bitmap_region(folha, 3, 180, 30, 36, pl->x + j * 36 + 3, pl->y + i * 36, 0);
			}
		}
	}
	if (pl->tipo == TIPO_PONTE) ponteDraw(pl);

	if (pl->tipo == TIPO_CANHAO) {
		//tubo primeiro, girando 45 graus por vez em volta do centro dele; o suporte vai na frente
		desenharGirado(folha, 39, 255, 33, 30, 15, 15, cx, cy, pl->angulo * ALLEGRO_PI / 4, 0);
		al_draw_bitmap_region(folha, 0, 263, 36, 25, pl->x, pl->y + pl->altura - 25, 0);
	}
	if (pl->tipo == TIPO_VENTILADOR) {		//o sprite sopra para cima

		int sx = 0;
		int sy = 288;		//desligado

		if (pl->ligado == true) {
			sx = ((pl->quadro / 2) % 3) * 72;
			sy = 306;
		}

		desenharGirado(folha, sx, sy, 72, 18, 36, 9, cx, cy, (pl->angulo - 6) * ALLEGRO_PI / 4, 0);
	}
	if (pl->tipo == TIPO_LASER) {
		desenharGirado(folha, pl->ligado ? 36 : 0, 324, 36, 36, 18, 18, cx, cy, pl->angulo * ALLEGRO_PI / 4, 0);
	}
	if (pl->tipo == TIPO_ESPELHO) {		//o sprite é o "\" (angulo 1); espelhado vira "/"
		al_draw_bitmap_region(folha, 0, 360, 36, 36, pl->x, pl->y, pl->angulo == 1 ? 0 : ALLEGRO_FLIP_HORIZONTAL);
	}
	if (pl->tipo == TIPO_ESTEIRA) {

		int sy = 396;
		if (pl->ligado == true && (pl->quadro / 4) % 2 == 1) sy = 432;		//segundo quadro

		for (int i = 0; i < quantos; i++) {

			//os sprites apontam para a esquerda; para a direita, a esteira inteira é espelhada
			int posicao = pl->sentido < 0 ? i : quantos - 1 - i;

			int sx = 36;		//centro
			if (posicao == 0) sx = 0;
			else if (posicao == quantos - 1) sx = 72;

			al_draw_bitmap_region(folha, sx, sy, 36, 36, pl->x + i * 36, pl->y, pl->sentido < 0 ? 0 : ALLEGRO_FLIP_HORIZONTAL);
		}
	}
	if (pl->tipo == TIPO_FRAGIL) {		//a mesma ponta serve para os dois lados (como na sua grama)

		if (quantos == 1) {		//um quadrado só: meia ponta de cada lado
			al_draw_bitmap_region(folha, 0, 468, 18, 36, pl->x, pl->y, 0);
			al_draw_bitmap_region(folha, 0, 468, 18, 36, pl->x + 18, pl->y, ALLEGRO_FLIP_HORIZONTAL);
		}
		else {
			for (int i = 0; i < quantos; i++) {
				if (i == 0) al_draw_bitmap_region(folha, 0, 468, 36, 36, pl->x, pl->y, 0);
				else if (i == quantos - 1) al_draw_bitmap_region(folha, 0, 468, 36, 36, pl->x + i * 36, pl->y, ALLEGRO_FLIP_HORIZONTAL);
				else al_draw_bitmap_region(folha, 36, 468, 36, 36, pl->x + i * 36, pl->y, 0);
			}
		}
	}
	if (pl->tipo == TIPO_PORTA_TEMPO) {		//atrás do jogador: moldura e folha esquerda
		al_draw_bitmap_region(folha, 0, 504, 27, 108, pl->x, pl->y, 0);
		al_draw_bitmap_region(folha, 65, 508, 13, 101, pl->x + 14 - pl->abertura, pl->y + 4, 0);	//corre
		al_draw_bitmap_region(folha, 54, 508, 11, 101, pl->x + 3, pl->y + 4, 0);					//parada
	}
	if (pl->tipo == TIPO_GERADOR) {
		al_draw_bitmap_region(folha, pl->bateria > 0 ? 36 : 0, 612, 36, 36, pl->x, pl->y, 0);

		//Com 1 de carga só a luz do meio fica acesa; cada carga a mais acende uma luz pequena
		static const int luzX[MAX_BATERIA - 1] = { 3, 9, 23, 29 };

		for (int i = 0; i < pl->bateria - 1 && i < MAX_BATERIA - 1; i++) {
			al_draw_bitmap_region(folha, 72, 643, 4, 4, pl->x + luzX[i], pl->y + 31, 0);
		}
	}

	if (pl->tipo == TIPO_IMA) al_draw_bitmap_region(folha, pl->ligado ? 72 : 0, 648, 72, 36, pl->x, pl->y, 0);

	if (pl->tipo == TIPO_MOLA) al_draw_bitmap_region(folha, 0, 684, 36, 36, pl->x, pl->y, 0);

	//angulo 0 = primeiro portal, 1 = segundo
	if (pl->tipo == TIPO_TELEPORTE) al_draw_bitmap_region(folha, pl->angulo == 1 ? 216 : 180, 0, 36, 72, pl->x, pl->y, 0);

	if (pl->tipo == TIPO_MOVEL) {		//ponta esquerda (36), meio (35, repetido) e ponta direita (36)
		int fim = pl->x + pl->largura - 36;

		for (int x = pl->x + 36; x < fim; x += 36) {
			al_draw_scaled_bitmap(folha, 185, 72, 35, 36, x, pl->y, 36, 36, 0);
		}
		al_draw_bitmap_region(folha, 149, 72, 36, 36, pl->x, pl->y, 0);
		al_draw_bitmap_region(folha, 220, 72, 36, 36, fim, pl->y, 0);

		//Seta no meio: o lado para onde ela anda com "Mover para a frente"
		float cx = pl->x + pl->largura / 2.0f;
		float cy = pl->y + 18;
		float s = (float)pl->sentido;

		al_draw_filled_triangle(cx + s * 11, cy, cx - s * 7, cy - 9, cx - s * 7, cy + 9, al_map_rgb(40, 30, 20));
		al_draw_filled_triangle(cx + s * 8, cy, cx - s * 5, cy - 6, cx - s * 5, cy + 6, al_map_rgb(250, 210, 60));
	}

	if (pl->tipo == TIPO_PLACA) al_draw_bitmap_region(folha, 220, 108, 36, 36, pl->x, pl->y, 0);

	if (pl->tipo == TIPO_BLOQUEIO) {		//faixas amarelas transparentes
		al_draw_filled_rectangle(pl->x, pl->y, pl->x + pl->largura, pl->y + pl->altura, al_map_rgba(120, 100, 0, 60));

		for (int d = -pl->altura; d < pl->largura; d += 18) {
			float x1 = pl->x + d;
			float y1 = pl->y + pl->altura;
			float x2 = pl->x + d + pl->altura;
			float y2 = pl->y;

			if (x1 < pl->x) { y1 -= pl->x - x1; x1 = pl->x; }
			if (x2 > pl->x + pl->largura) { y2 += x2 - (pl->x + pl->largura); x2 = pl->x + pl->largura; }

			al_draw_line(x1, y1, x2, y2, al_map_rgba(150, 130, 0, 90), 3);
		}
		al_draw_rectangle(pl->x, pl->y, pl->x + pl->largura, pl->y + pl->altura, al_map_rgba(160, 140, 0, 150), 2);
	}
}

//Fábrica de inimigos: a boca fica na direita do sprite (espelhada, na esquerda).
//Cada carga acende uma das 5 luzes
static void fabricaDraw(Platform* pl) {

	static const int luzX[MAX_BATERIA] = { 5, 12, 19, 26, 33 };	//luzes apagadas no sprite
	bool espelhada = pl->sentido < 0;

	al_draw_bitmap_region(pl->bloco, 184, 216, 72, 72, pl->x, pl->y, espelhada ? ALLEGRO_FLIP_HORIZONTAL : 0);

	for (int i = 0; i < pl->bateria && i < MAX_BATERIA; i++) {
		int x = espelhada ? 72 - luzX[i] - 5 : luzX[i];
		al_draw_bitmap_region(pl->bloco, 178, 221, 5, 47, pl->x + x, pl->y + 5, 0);
	}
}

//Chamar DEPOIS de desenhar jogador e inimigos: porta temporizada e fábrica de inimigos
//(a patrulha nasce dentro da fábrica e aparece saindo pela boca)
void platformDrawFrente(Platform* pl) {

	if (pl->tipo == TIPO_FABRICA) {
		fabricaDraw(pl);
		return;
	}

	if (pl->tipo != TIPO_PORTA_TEMPO || pl->destruido == true) return;

	ALLEGRO_BITMAP* folha = pl->bloco;

	al_draw_bitmap_region(folha, 79, 508, 13, 101, pl->x + 27 + pl->abertura, pl->y + 4, 0);	//corre
	al_draw_bitmap_region(folha, 92, 508, 12, 101, pl->x + 40, pl->y + 4, 0);					//parada
	al_draw_bitmap_region(folha, 27, 504, 27, 108, pl->x + 27, pl->y, 0);

	if (pl->aberto == false) return;		//fechada: luzes apagadas

	//Acendem em ordem: vermelha ao abrir, amarela com 1/3 do tempo, verde com 2/3.
	//Se algo segurar a porta, o tempo fica em 1 e as três continuam acesas
	al_draw_bitmap_region(folha, 105, 517, 4, 4, pl->x + 7, pl->y + 2, 0);
	if (pl->tempo <= TEMPO_PORTA * 2 / 3) al_draw_bitmap_region(folha, 105, 512, 4, 4, pl->x + 25, pl->y + 2, 0);
	if (pl->tempo <= TEMPO_PORTA / 3) al_draw_bitmap_region(folha, 105, 507, 4, 4, pl->x + 43, pl->y + 2, 0);
}

//Borda laranja = pode ser programada com a arma de blocos (aparece com a tecla F)
//Objetos que poderiam receber programa, mas estão travados, ficam com a borda amarela
static bool objetoProgramavel(int tipo) {
	return tipo == TIPO_PONTE || tipo == TIPO_CANHAO || tipo == TIPO_VENTILADOR || tipo == TIPO_LASER ||
		tipo == TIPO_ESPELHO || tipo == TIPO_ESTEIRA || tipo == TIPO_PORTA_TEMPO || tipo == TIPO_GERADOR ||
		tipo == TIPO_IMA || tipo == TIPO_MOVEL || tipo == TIPO_FABRICA;
}

void platformDestaque(Platform* pl) {
	if (pl->destruido == true) return;

	if (pl->programavel == true) {
		al_draw_rectangle(pl->x - 2, pl->y - 2, pl->x + pl->largura + 2, pl->y + pl->altura + 2, al_map_rgb(255, 150, 30), 3);
	}
	else if (objetoProgramavel(pl->tipo) || pl->tipo == TIPO_BLOQUEIO) {
		al_draw_rectangle(pl->x - 2, pl->y - 2, pl->x + pl->largura + 2, pl->y + pl->altura + 2, al_map_rgb(250, 220, 40), 3);
	}
};
