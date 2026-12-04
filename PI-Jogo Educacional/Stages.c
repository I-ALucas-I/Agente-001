#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/keyboard.h>
#include <allegro5/mouse.h>
#include <allegro5/allegro_image.h>
#include <string.h>
#include "Player.h"
#include "Enemie.h"
#include "Background.h"
#include "Audio.h"
#include "Collision.h"
#include "MenuCodigo.h"
#include "Objetos.h"
#include "FaseTeste.h"
#include "Fases.h"
#include "Fonte.h"
#include <stdio.h>
#include "Tela.h"
#include "stages.h"


#define MAX_JOGADORES 7         // robô de serviço + até 5 robôs + o humano
#define CARGAS_TESTE 24         // sala de testes

static void playerSoltarMouse(Mouse* m) {
	m->mouse.b_left = false;
	m->mouse.b_right = false;
}

//Tiro que já acertou algo, ou que saiu da tela, deixa o lugar livre
static void reciclarTiros(Shot* left_s, int left_quantos, Shot* right_s, int right_quantos) {

	for (int i = 0; i < left_quantos; i++) {
		if (left_s[i].leftActive == true && (left_s[i].leftUsed == true ||
			left_s[i].leftShotX < -20 || left_s[i].leftShotX > 1100 || left_s[i].leftShotY < -20 || left_s[i].leftShotY > 740)) {
			left_s[i].leftActive = false;
			left_s[i].leftUsed = false;
		}
	}

	for (int i = 0; i < right_quantos; i++) {
		if (right_s[i].rightActive == true && (right_s[i].rightUsed == true ||
			right_s[i].rightShotX < -20 || right_s[i].rightShotX > 1100 || right_s[i].rightShotY < -20 || right_s[i].rightShotY > 740)) {
			right_s[i].rightActive = false;
			right_s[i].rightUsed = false;
		}
	}
}

static void contarTiros(Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, int* entidades, int* blocos) {

	*entidades = 0;
	*blocos = 0;

	for (int i = 0; i < left_quantos; i++) if (left_s[i].leftActive == true) (*entidades)++;
	for (int i = 0; i < right_quantos; i++) if (right_s[i].rightActive == true) (*blocos)++;
}

//Canto de cima à esquerda (sprites do agente_001_menu.png): o humano e os robôs que ainda
//sobram, as cargas da arma de blocos e, embaixo, as da arma de entidades
static void hudDraw(Game* jogo, Player jogador[], int quantosPlayers, int cargas[]) {

	ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
	char texto[16];

	//Robôs que ainda podem ser usados (o que está em uso conta), como no menu de programação
	int robos = 0;
	for (int i = 0; i < quantosPlayers - 1; i++) {
		if (jogador[i].used == false && (jogador[i].active == false || jogador[i].inUse == true)) robos++;
	}

	al_draw_bitmap_region(jogo->bitmapMenu, 1104, 391, 24, 22, 10, 10, 0);       //humano
	al_draw_bitmap_region(jogo->bitmapMenu, 1081, 391, 22, 22, 40, 10, 0);       //robô
	snprintf(texto, sizeof(texto), "%d", robos);
	textoSombra(texto, 68, 10, 2, branco);

	al_draw_bitmap_region(jogo->bitmapMenu, 1081, 414, 22, 22, 10, 38, 0);       //arma de blocos
	snprintf(texto, sizeof(texto), "%d", cargas[ARMA_BLOCOS]);
	textoSombra(texto, 40, 38, 2, branco);

	al_draw_bitmap_region(jogo->bitmapMenu, 1104, 414, 24, 22, 10, 66, 0);       //arma de entidades
	snprintf(texto, sizeof(texto), "%d", cargas[ARMA_ENTIDADES]);
	textoSombra(texto, 40, 66, 2, branco);
}

//--------------------------------------------------
//  Pausa, derrota e vitória (sprites do agente_001_menu.png)
//--------------------------------------------------

//Pedaço da imagem do menu e onde ele fica na tela. largura 0 = não existe
typedef struct {
	int sx, sy;                 //na imagem
	int x, y, largura, altura;  //na tela
} Peca;

//Derrota e vitória: 330 x 193, no meio da tela. Os botões ficam na mesma posição dentro dos dois
#define PAINEL_X ((1080 - 330) / 2)
#define PAINEL_Y ((720 - 193) / 2)

static const Peca PAINEL_DERROTA = { 1081, 438, PAINEL_X, PAINEL_Y, 330, 193 };
static const Peca PAINEL_VITORIA = { 1247, 197, PAINEL_X, PAINEL_Y, 330, 193 };
static const Peca BOTAO_RECOMECAR = { 0, 0, PAINEL_X + 128, PAINEL_Y + 104, 78, 32 };      //(1209, 542) na imagem
static const Peca BOTAO_PROXIMA = { 0, 0, PAINEL_X + 131, PAINEL_Y + 104, 71, 32 };        //(1378, 301) na imagem
static const Peca BOTAO_SAIR_PAINEL = { 0, 0, PAINEL_X + 146, PAINEL_Y + 144, 41, 17 };    //(1227, 582) na imagem

//Pausa: o símbolo no meio da tela e o botão de sair um pouco abaixo
static const Peca SIMBOLO_PAUSA = { 1130, 391, (1080 - 33) / 2, (720 - 45) / 2, 33, 45 };
static const Peca BOTAO_SAIR_PAUSA = { 1165, 391, (1080 - 41) / 2, (720 - 45) / 2 + 45 + 12, 41, 17 };

static bool clicouEm(Game* jogo, Peca p) {
	return jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT &&
		jogo->event.mouse.x >= p.x && jogo->event.mouse.x <= p.x + p.largura &&
		jogo->event.mouse.y >= p.y && jogo->event.mouse.y <= p.y + p.altura;
}

static void pecaDraw(Game* jogo, Peca p) {
	if (p.largura > 0) al_draw_bitmap_region(jogo->bitmapMenu, p.sx, p.sy, p.largura, p.altura, p.x, p.y, 0);
}

//Mostra as peças por cima do último quadro do jogo (que fica parado) e espera o jogador escolher.
//Devolve 1 = principal (clique em "principal" ou teclaPrincipal), 0 = sair (clique em "sair" ou teclaSair),
//-1 = fechou a janela
static int painel(Game* jogo, Mouse* m, Peca desenho1, Peca desenho2, Peca principal, Peca sair, int teclaPrincipal, int teclaSair) {

	ALLEGRO_BITMAP* fundo = al_clone_bitmap(jogo->tela);     //o quadro em que o jogo parou

	al_flush_event_queue(jogo->eventQueue);
	playerSoltarMouse(m);

	int escolha = -2;
	bool desenhar = true;

	while (escolha == -2) {

		if (desenhar == true) {
			al_clear_to_color(al_map_rgb(0, 0, 0));
			if (fundo != NULL) al_draw_bitmap(fundo, 0, 0, 0);
			pecaDraw(jogo, desenho1);
			pecaDraw(jogo, desenho2);
			al_draw_bitmap_region(jogo->bitmapMenu, 1235, 197, 9, 12, m->mouseX, m->mouseY, 0);     //cursor do menu
			telaMostrar(jogo);
		}

		al_wait_for_event(jogo->eventQueue, &jogo->event);
		telaEvento(jogo);       //F11 e posição do mouse

		if (jogo->event.type == ALLEGRO_EVENT_MOUSE_AXES) {
			m->mouseX = jogo->event.mouse.x;
			m->mouseY = jogo->event.mouse.y;
		}

		if (jogo->event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) escolha = -1;
		else if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == teclaPrincipal) escolha = 1;
		else if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == teclaSair) escolha = 0;
		else if (principal.largura > 0 && clicouEm(jogo, principal)) escolha = 1;
		else if (clicouEm(jogo, sair)) escolha = 0;

		desenhar = telaHoraDeDesenhar(jogo);
	}

	if (fundo != NULL) al_destroy_bitmap(fundo);

	if (escolha != -1) al_flush_event_queue(jogo->eventQueue);     //o clique não vale para o jogo
	playerSoltarMouse(m);

	return escolha;
}

ResultadoFase stage(Game* jogo, Mouse* m, int fase) {

	//fase 0 = sala de testes dos objetos; 1 a 15 = as fases do jogo (Fases.c)
	if (fase >= FASE_SALA_TESTES && fase <= QUANTAS_FASES) {

        bool fim = false;
        ResultadoFase resultado = FASE_ABANDONADA;

        // Programas das duas armas. Ficam fora do laço para durar a fase inteira

        MenuCodigo menuCodigo;
        //Os blocos são liberados pelo número da fase. A tecla L libera todos
        int nivelFase = fase == FASE_SALA_TESTES ? NIVEL_TUDO : fase;
        menuCodigoIniciar(&menuCodigo, nivelFase);
        bool tudoLiberado = false;

        bool destaque = false;      //bordas ligadas e desligadas com a tecla F

        //Recursos da fase: robôs e cargas valem para as 3 telas

        int robosFase = 2;
        int cargas[2] = { CARGAS_TESTE, CARGAS_TESTE };

        if (fase != FASE_SALA_TESTES) {
            robosFase = faseInfo(fase)->robos;
            cargas[ARMA_ENTIDADES] = faseInfo(fase)->cargasEntidades;
            cargas[ARMA_BLOCOS] = faseInfo(fase)->cargasBlocos;
        }

        // Robôs que a fase ainda tem. Passam de uma tela para a outra

        int robosGuardados = robosFase;

        //Mensagem curta no meio da tela (por exemplo: sem cargas)
        const char* mensagem = "";
        int tempoMensagem = 0;

        // Um único bloco de código para as 3 telas: cada volta monta e joga uma tela

        for (int subfase = 1; subfase <= 3 && fim == false; subfase++) {

            bool proximaTela = false;
            bool reiniciarTela = false;     //tecla R
            bool reiniciarFase = false;     //tecla Backspace (apagar)

            //O que o jogador tinha ao entrar nesta tela (para a tecla R devolver)
            int robosEntrada = robosGuardados;
            int cargasEntrada[2] = { cargas[0], cargas[1] };

            //Player, inimigos e "blocos" serão posicionados pela grid

            //--------------------------------------------------
            //                                                  
            //          Grid 15x10: 30 -> x e 20 -> y           
            //                                                  
            //          /--------------------------             
            //          | 1-1 | 2-1 |                           
            //          |-----|-----|                           
            //          | 1-2 | 2-2 |                           
            //          |-----|-----|                           
            //                                                 
            //--------------------------------------------------


            // Criando plataforma de nascimento dos robôs 1x3 || 1-1 | 1-2 | 1-3 ||

            Platform nascimento = { 0 };
            nascimento.tipo = 4;
            Platform* nascimentoP = &nascimento;

            //  Tudo o que está na tela entra no "cenario" (veja Objetos.h)

            Cenario cenario;

            //Plataformas, objetos e inimigos da tela (montados em Fases.c ou FaseTeste.c)
            Platform objetos[MAX_OBJETOS_FASE] = { 0 };
            Enemie extras[MAX_EXTRAS_FASE] = { 0 };

        //  Iniciando array do jogador

            Player jogador[MAX_JOGADORES] = { 0 };
            //A posição 0 fica reservada para o robô de serviço de algumas telas
            int quantosPlayers = robosFase + 2;

            for (int i = 0; i < quantosPlayers; i++) {
                //                                   coordenada na grid
                //                                            |
                //                                            V
                jogador[i].x = ((jogo->width / 90) * 3) * 3 - ((jogo->width / 90) * 3);
                jogador[i].y = ((jogo->height / 60) * 3) * 16 - ((jogo->height / 60) * 3);
                jogador[i].largura = 30;        // largura de colisão, igual parado ou andando
                jogador[i].altura = (jogo->height / 60) * 3;
                jogador[i].velocidade = 6;
                jogador[i].velY = 0;
                jogador[i].standing = true;
                jogador[i].active = false;
                jogador[i].inUse = false;
                jogador[i].used = false;
                jogador[i].keyboard.a_pressed = false;
                jogador[i].keyboard.d_pressed = false;
                jogador[i].keyboard.w_pressed = false;
                jogador[i].anima = 1;
                jogador[i].quadro = 0;
                jogador[i].olhar = 1;
                jogador[i].player = jogo->bitmapPlayer;
                jogador[i].gun = jogo->bitmapArmaRobo;
                jogador[i].virouBloco = false;
                execucaoReiniciar(&jogador[i].exec);
                memset(&jogador[i].mov, 0, sizeof(jogador[i].mov));
                jogador[i].carregado = false;
                jogador[i].protegido = false;
                jogador[i].noTeleporte = false;

                if (i == quantosPlayers - 1) {
                    jogador[i].active = true;
                    jogador[i].gun = jogo->bitmapArmaAgente;

                    //O humano agora morre se o inimigo encostar, então começa
                    //à direita do nascimento (grid x = 20), fora do caminho dele
                    jogador[i].x = ((jogo->width / 90) * 3) * 20 - ((jogo->width / 90) * 3);
                }
            }

            //  Ponteiro para saber corpo ativo do player

            //  As primeiras posições são dos robôs já gastos em telas anteriores.
            //  Sem nenhum robô guardado, a tela começa direto com o humano

            int primeiro = quantosPlayers - 1 - robosGuardados;

            for (int i = 0; i < primeiro; i++) jogador[i].used = true;

            jogador[primeiro].active = true;
            jogador[primeiro].inUse = true;

            int playerAtual = primeiro;
            int* pa = &playerAtual;

            //  Robô de serviço: já está abandonado na tela. Não é um dos robôs da fase

            int xPreso = 0;
            int yPreso = 0;

            if (fase != FASE_SALA_TESTES && faseRoboPreso(fase, subfase, &xPreso, &yPreso) == true) {
                jogador[0].used = false;
                jogador[0].active = true;
                jogador[0].inUse = false;
                jogador[0].x = xPreso;
                jogador[0].y = yPreso;
            }

            cenarioIniciar(&cenario, jogador, quantosPlayers, pa);

            //  Montando o cenário (a ordem de montagem é a ordem das colisões)

            if (fase == FASE_SALA_TESTES) faseTesteMontar(&cenario, subfase, jogo, nascimentoP, objetos, extras);
            else faseMontar(&cenario, fase, subfase, jogo, nascimentoP, objetos, extras);

            //  Tela sem plataforma de nascimento: começa com o humano.
            //  Os robôs que sobraram continuam guardados para as próximas telas

            //  Exceção: a tela diz onde um robô já começa em uso (faseRoboEmUso)

            int xUso = 0;
            int yUso = 0;

            if (nascimento.largura == 0 && playerAtual != quantosPlayers - 1) {
                if (fase != FASE_SALA_TESTES && faseRoboEmUso(fase, subfase, &xUso, &yUso) == true) {
                    jogador[playerAtual].x = xUso;
                    jogador[playerAtual].y = yUso;
                }
                else {
                    jogador[playerAtual].active = false;
                    jogador[playerAtual].inUse = false;
                    playerAtual = quantosPlayers - 1;
                    jogador[playerAtual].inUse = true;
                }
            }

            //  O primeiro robô começa em cima do nascimento

            else if (playerAtual != quantosPlayers - 1) {
                jogador[playerAtual].x = nascimento.x + (nascimento.largura / 6 * 2);
                jogador[playerAtual].y = nascimento.y - (jogador[playerAtual].altura * 2);
            }

            //  Iniciando array de tiros

            Shot leftShots[5];
            int leftShotQuantos = 5;

            for (int i = 0; i < leftShotQuantos; i++) {

                leftShots[i].leftActive = false;
                leftShots[i].leftUsed = false;
            }

            Shot rightShots[5];
            int rightShotQuantos = 5;

            for (int i = 0; i < rightShotQuantos; i++) {

                rightShots[i].rightActive = false;
                rightShots[i].rightUsed = false;
            }

            //  Ponteiro para tiros nas functions

            Shot* left_s = &leftShots[0];
            Shot* right_s = &rightShots[0];

            telaPosicionarMouse(jogo, m->mouseX, m->mouseY);

            menuCodigo.limite = fase == FASE_SALA_TESTES ? 0 : faseLimiteBlocos(fase, subfase);
            menuCodigo.travar = fase != FASE_SALA_TESTES && faseTravaPrograma(fase, subfase);
            menuCodigo.travada[0] = false;
            menuCodigo.travada[1] = false;

            while (proximaTela == false) {

                if (fim == true) break;

                //Fazendo fila de eventos

                al_wait_for_event(jogo->eventQueue, &jogo->event);
                telaEvento(jogo);       //F11 e posição do mouse

                //A lógica roda em todos os eventos, mas o desenho só quando isto for true
                bool desenhar = telaHoraDeDesenhar(jogo);

                //Menu de programação (tecla E). Enquanto está aberto, a fase fica congelada

                bool apertouE = jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_E;

                //Tecla L: libera todos os blocos (e volta ao normal se apertar de novo)

                if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_L && fase != FASE_SALA_TESTES) {
                    tudoLiberado = !tudoLiberado;
                    menuCodigoNivel(&menuCodigo, tudoLiberado ? NIVEL_TUDO : nivelFase);
                    mensagem = tudoLiberado ? "Todos os programas liberados (L volta ao normal)" : "Só os programas desta fase";
                    tempoMensagem = 3 * TICKS_POR_SEGUNDO;
                    if (menuCodigo.aberto == false) continue;
                }

                //(o "X" da janela passa direto, para não ser engolido pelo menu)

                if ((menuCodigo.aberto == true || apertouE == true) && jogo->event.type != ALLEGRO_EVENT_DISPLAY_CLOSE) {

                    if (apertouE == true) {
                        menuCodigo.aberto = !menuCodigo.aberto;

                        //Evita que uma tecla ou botão fique "preso" ao voltar
                        playerSoltarTeclas(&jogador[playerAtual]);
                        m->mouse.b_left = false;
                        m->mouse.b_right = false;
                    }
                    else {
                        menuCodigoControl(&menuCodigo, m, jogo->event);
                    }

                    if (menuCodigo.aberto == true && desenhar == true) {

                        //Robôs que ainda podem ser usados (o que está em uso conta)
                        menuCodigo.robos = 0;
                        for (int i = 0; i < quantosPlayers - 1; i++) {
                            if (jogador[i].used == false && (jogador[i].active == false || jogador[i].inUse == true)) menuCodigo.robos++;
                        }

                        menuCodigoDraw(&menuCodigo, m, jogo->bitmapMenu, jogo->bitmapInimigos, jogo->bitmapBlocos, cargas);
                        telaMostrar(jogo);
                    }

                    //F11 ou janela redimensionada com o menu aberto: o próximo timer redesenha

                    continue;
                }

                int playerAnterior = playerAtual;

                playerSystem(jogador, quantosPlayers, pa, jogo->event);

                Player* p = &jogador[playerAtual];

                //Tecla F liga e desliga as bordas

                if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_F) destaque = !destaque;

                //Executando os programas: plataformas e objetos, depois inimigos

                if (jogo->event.type == ALLEGRO_EVENT_TIMER) {

                    for (int i = 0; i < cenario.quantasPlataformas; i++) {
                        platformCodigo(cenario.plataformas[i], &cenario, jogo->event);
                    }

                    for (int i = 0; i < cenario.quantosInimigos; i++) {
                        enemieCodigo(cenario.inimigos[i], &cenario, p->x, jogo->event);
                    }
                }

                //Chamando function playerMove, gun e shots
                //Todos os corpos passam por aqui; o teclado só vale para o que está em uso

                for (int i = 0; i < quantosPlayers; i++) {

                    playerCodigo(&jogador[i], &cenario, p->x, jogo->event);

                    playerMove(&jogador[i], jogo->event);

                    //Robô não sai pela direita da tela: só o humano passa
                    if (i < quantosPlayers - 1 && jogador[i].x > jogo->width - 36) jogador[i].x = jogo->width - 36;
                }

                //Um tiro que acertou algo ou saiu da tela libera o lugar para o próximo
                if (jogo->event.type == ALLEGRO_EVENT_TIMER) reciclarTiros(left_s, leftShotQuantos, right_s, rightShotQuantos);

                //Cada disparo gasta 1 carga. Arma sem programa não dispara (e não gasta)

                //Programa maior que o limite da tela também não dispara
                bool cabe[2];
                for (int a = 0; a < 2; a++) cabe[a] = menuCodigo.limite == 0 || codigoTamanho(&menuCodigo.armas[a]) <= menuCodigo.limite;

                int podeEntidades = cargas[ARMA_ENTIDADES] > 0 && menuCodigo.armas[ARMA_ENTIDADES].quantos > 0 && cabe[ARMA_ENTIDADES] ? leftShotQuantos : 0;
                int podeBlocos = cargas[ARMA_BLOCOS] > 0 && menuCodigo.armas[ARMA_BLOCOS].quantos > 0 && cabe[ARMA_BLOCOS] ? rightShotQuantos : 0;

                if (jogo->event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
                    int arma = -1;
                    if (jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT && podeEntidades == 0) arma = ARMA_ENTIDADES;
                    if (jogo->event.mouse.button == ALLEGRO_MOUSE_BUTTON_RIGHT && podeBlocos == 0) arma = ARMA_BLOCOS;

                    //Arma sem programa: o clique só não faz nada
                    if (arma >= 0 && menuCodigo.armas[arma].quantos > 0) {
                        if (cabe[arma] == false) mensagem = "Programa grande demais para esta tela: aperte E";
                        else mensagem = "Sem cargas nesta arma: R recomeça a tela";
                        tempoMensagem = 3 * TICKS_POR_SEGUNDO;
                    }
                }

                int antesEntidades, antesBlocos;
                contarTiros(left_s, leftShotQuantos, right_s, rightShotQuantos, &antesEntidades, &antesBlocos);

                gun(m, left_s, podeEntidades, right_s, podeBlocos, p, jogo->event);

                int depoisEntidades, depoisBlocos;
                contarTiros(left_s, leftShotQuantos, right_s, rightShotQuantos, &depoisEntidades, &depoisBlocos);

                cargas[ARMA_ENTIDADES] -= depoisEntidades - antesEntidades;
                cargas[ARMA_BLOCOS] -= depoisBlocos - antesBlocos;

                if (menuCodigo.travar && depoisEntidades > antesEntidades) menuCodigo.travada[ARMA_ENTIDADES] = true;
                if (menuCodigo.travar && depoisBlocos > antesBlocos) menuCodigo.travada[ARMA_BLOCOS] = true;

                if (jogo->event.type == ALLEGRO_EVENT_TIMER && tempoMensagem > 0) tempoMensagem--;

                shot(left_s, leftShotQuantos, right_s, rightShotQuantos, jogo->event);

                for (int i = 0; i < cenario.quantosInimigos; i++) {
                    enemieMove(cenario.inimigos[i], jogo->event);
                }

                //Atualizando colisão quando o timer atualiza

                if (jogo->event.type == ALLEGRO_EVENT_TIMER) {

                    //Primeiro os tiros que acertam algo programável

                    codigoShotCollision(&cenario, left_s, leftShotQuantos, right_s, rightShotQuantos,
                        &menuCodigo.armas[ARMA_ENTIDADES], &menuCodigo.armas[ARMA_BLOCOS]);

                    //Colisão com o cenário para todos os corpos presentes

                    for (int i = 0; i < quantosPlayers; i++) {

                        if (jogador[i].active == false || jogador[i].virouBloco == true || jogador[i].carregado == true) continue;

                        Player* corpo = &jogador[i];

                        corpo->standing = false;

                        for (int j = 0; j < cenario.quantasPlataformas; j++) {
                            plataformCollision(corpo, left_s, leftShotQuantos, right_s, rightShotQuantos, cenario.plataformas[j]);
                        }

                        //Corpos transformados em bloco funcionam como plataformas

                        for (int j = 0; j < quantosPlayers; j++) {
                            if (jogador[j].active && jogador[j].virouBloco) {
                                Platform bloco = corpoBloco(&jogador[j]);
                                plataformCollision(corpo, left_s, leftShotQuantos, right_s, rightShotQuantos, &bloco);
                            }
                        }
                    }

                    //Cada inimigo: primeiro contra os corpos, depois contra o cenário

                    for (int k = 0; k < cenario.quantosInimigos; k++) {

                        Enemie* e = cenario.inimigos[k];

                        if (e->carregado == true) continue;

                        e->noChao = false;      //enemiePlatformCollision marca quando pisa em algo

                        enemieCollision(jogador, quantosPlayers, left_s, leftShotQuantos, right_s, rightShotQuantos, pa, e);

                        for (int j = 0; j < cenario.quantasPlataformas; j++) {
                            enemiePlatformCollision(cenario.plataformas[j], e);
                        }

                        for (int j = 0; j < quantosPlayers; j++) {
                            if (jogador[j].active && jogador[j].virouBloco) {
                                Platform bloco = corpoBloco(&jogador[j]);
                                enemiePlatformCollision(&bloco, e);
                            }
                        }

                        //As chamas acesas são parede para os inimigos (o blindado atravessa)

                        for (int j = 0; j < cenario.quantasPlataformas && e->tipo != INIMIGO_BLINDADO; j++) {
                            Platform* fogo = cenario.plataformas[j];

                            if (fogo->tipo == TIPO_FIREWALL && fogo->aberto == false) {
                                Platform parede = { 0 };
                                firewallChamas(fogo, &parede.x, &parede.y, &parede.largura, &parede.altura);
                                enemiePlatformCollision(&parede, e);
                            }
                        }

                        //Outros inimigos em forma de bloco também são chão e parede

                        for (int j = 0; j < cenario.quantosInimigos; j++) {
                            if (j != k && cenario.inimigos[j]->mudar != 0 && cenario.inimigos[j]->carregado == false) {
                                Platform bloco = corpoInimigo(cenario.inimigos[j]);
                                enemiePlatformCollision(&bloco, e);
                            }
                        }
                    }

                    //Esteira, mola, ventilador, ímã, teleporte, laser, botões, balas...

                    objetosAtualizar(&cenario, jogo->event);
                }

                //Criando robôs do player na plataforma de nascimento

                //Sem plataforma de nascimento o próximo robô não entra: fica guardado e o humano assume

                if (playerAnterior != playerAtual && nascimento.largura == 0 && playerAtual != quantosPlayers - 1) {
                    jogador[playerAtual].active = false;
                    jogador[playerAtual].inUse = false;
                    playerAtual = quantosPlayers - 1;
                    jogador[playerAtual].inUse = true;
                }

                if (playerAnterior != playerAtual) {

                    p = &jogador[playerAtual];

                    if (playerAtual != quantosPlayers - 1) {

                        p->x = nascimento.x + nascimento.largura / 2 - p->largura / 2;

                        p->y = nascimento.y - p->altura * 2;
                        p->velY = 0;
                    }

                    p->protegido = false;

                }

                //R recomeça a tela e Backspace recomeça a fase inteira

                if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_R) reiniciarTela = true;
                if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) reiniciarFase = true;

                if (jogo->event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) fim = true;

                //ESC pausa: o jogo para até apertar ESC de novo. O botão "sair" volta ao menu de fases

                if (jogo->event.type == ALLEGRO_EVENT_KEY_DOWN && jogo->event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {

                    playerSoltarTeclas(&jogador[playerAtual]);

                    Peca nada = { 0 };
                    int escolha = painel(jogo, m, SIMBOLO_PAUSA, BOTAO_SAIR_PAUSA, nada, BOTAO_SAIR_PAUSA, ALLEGRO_KEY_ESCAPE, 0);

                    if (escolha != 1) {
                        fim = true;
                        resultado = FASE_ABANDONADA;
                    }
                }

                //Se o humano (último do array) morreu, a fase acaba

                bool humanoMorreu = jogador[quantosPlayers - 1].used;

                //Limpando janela e desenhando o quadro (a morte sempre é desenhada)

                if (desenhar == true || humanoMorreu == true) {

                    al_clear_to_color(al_map_rgb(255, 255, 255));

                    al_draw_bitmap_region(jogo->bitmapBackground, 0, 0, 1080, 720, 0, 0, 0);

                    //Desenhando plataformas

                    for (int i = 0; i < cenario.quantasPlataformas; i++) {
                        Platform* pl = cenario.plataformas[i];
                        platformDraw(pl, pl->largura / 36, pl->altura / 36);
                    }

                    //Chamando function playerDraw, gunDraw e enemieDraw

                    playerDraw(jogador, quantosPlayers);
                    for (int i = 0; i < cenario.quantosInimigos; i++) {
                        enemieDraw(cenario.inimigos[i]);
                    }
                    //O que fica na frente do jogador (porta temporizada)
                    for (int i = 0; i < cenario.quantasPlataformas; i++) {
                        platformDrawFrente(cenario.plataformas[i]);
                    }

                    objetosDraw(&cenario);      //lasers e balas
                    gunDraw(m, left_s, leftShotQuantos, right_s, rightShotQuantos, p);

                    //Bordas da tecla F: laranja (blocos), ciano (inimigos) e vermelha (robôs abandonados)

                    if (destaque == true) {
                        for (int i = 0; i < cenario.quantasPlataformas; i++) {
                            platformDestaque(cenario.plataformas[i]);
                        }
                        for (int i = 0; i < cenario.quantosInimigos; i++) {
                            if (cenario.inimigos[i]->tipo != INIMIGO_CAIXA) enemieDestaque(cenario.inimigos[i]);
                        }
                        playerDestaque(jogador, quantosPlayers);
                    }

                    //Avisos em cima de quem está com programa

                    for (int i = 0; i < cenario.quantasPlataformas; i++) {
                        Platform* pl = cenario.plataformas[i];
                        avisoDraw(&pl->exec, pl->x, pl->y, pl->largura);
                        porDraw(&pl->exec, pl->x, pl->y + pl->altura, pl->largura);
                    }
                    for (int i = 0; i < cenario.quantosInimigos; i++) {
                        Enemie* e = cenario.inimigos[i];
                        avisoDraw(&e->exec, e->x, e->y, e->largura);
                        porDraw(&e->exec, e->x, e->y + e->altura, e->largura);
                    }

                    for (int i = 0; i < quantosPlayers; i++) {
                        if (jogador[i].active == false) continue;
                        avisoDraw(&jogador[i].exec, jogador[i].x, jogador[i].y, jogador[i].largura);
                        porDraw(&jogador[i].exec, jogador[i].x, jogador[i].y + jogador[i].altura * 2, jogador[i].largura);
                    }


                    hudDraw(jogo, jogador, quantosPlayers, cargas);

                    if (tempoMensagem > 0) {
                        int largura = textoLargura(mensagem, 2);
                        al_draw_filled_rectangle(530 - largura / 2, 88, 550 + largura / 2, 118, al_map_rgba(8, 10, 18, 220));
                        textoCentro(mensagem, 540, 92, 2, al_map_rgb(255, 215, 80));
                    }

                    if (humanoMorreu == true) {

                        //Marca vermelha onde ele estava e uma borda na tela
                        int x = jogador[quantosPlayers - 1].x;
                        int y = jogador[quantosPlayers - 1].y;

                        al_draw_line(x, y + 18, x + 36, y + 54, al_map_rgb(230, 40, 40), 8);
                        al_draw_line(x + 36, y + 18, x, y + 54, al_map_rgb(230, 40, 40), 8);
                        al_draw_rectangle(6, 6, jogo->width - 6, jogo->height - 6, al_map_rgb(230, 40, 40), 12);
                    }

                    telaMostrar(jogo);
                }

                if (humanoMorreu == true) fim = true;

                if (humanoMorreu == true) {
                    tocarSom(somMorte);
                    al_rest(1.0);       //tempo para o jogador ver o que aconteceu

                    //A morte do humano encerra a fase: recomeçar (ou Enter) joga a fase inteira de novo,
                    //sair (ou ESC) volta ao menu de fases
                    Peca nada = { 0 };
                    int escolha = painel(jogo, m, PAINEL_DERROTA, nada, BOTAO_RECOMECAR, BOTAO_SAIR_PAINEL, ALLEGRO_KEY_ENTER, ALLEGRO_KEY_ESCAPE);

                    resultado = escolha == 1 ? FASE_PERDIDA : FASE_ABANDONADA;
                }

                //A tela só é vencida quando o humano (último do array) sai pela direita

                if (humanoMorreu == false && jogador[quantosPlayers - 1].x > jogo->width) proximaTela = true;

                if (reiniciarTela == true || reiniciarFase == true) break;
            }

            //  Reiniciar devolve o que o jogador tinha ao entrar (na tela ou na fase)

            if ((reiniciarTela == true || reiniciarFase == true) && fim == false) {

                playerSoltarMouse(m);

                if (reiniciarFase == true) {
                    robosGuardados = robosFase;
                    cargas[ARMA_ENTIDADES] = fase == FASE_SALA_TESTES ? CARGAS_TESTE : faseInfo(fase)->cargasEntidades;
                    cargas[ARMA_BLOCOS] = fase == FASE_SALA_TESTES ? CARGAS_TESTE : faseInfo(fase)->cargasBlocos;
                    subfase = 0;        //o for soma 1: volta para a tela 1
                }
                else {
                    robosGuardados = robosEntrada;
                    cargas[ARMA_ENTIDADES] = cargasEntrada[ARMA_ENTIDADES];
                    cargas[ARMA_BLOCOS] = cargasEntrada[ARMA_BLOCOS];
                    subfase--;          //o for soma 1: repete a mesma tela
                }
                continue;
            }

            //  Para a próxima tela vão os robôs guardados com H ou que nem entraram.
            //  Robôs mortos ou abandonados nesta tela ficam para trás

            robosGuardados = 0;

            for (int i = 0; i < quantosPlayers - 1; i++) {
                if (jogador[i].active == false && jogador[i].used == false) robosGuardados++;
            }

            //Passou pela terceira tela: fase concluída

            if (subfase == 3 && proximaTela == true && fim == false) {

                //Próxima fase (ou Enter) segue o jogo; sair (ou ESC) volta ao menu de fases.
                //Nos dois casos a próxima fase fica liberada
                Peca nada = { 0 };
                tocarSom(somPassou);
                int escolha = painel(jogo, m, PAINEL_VITORIA, nada, BOTAO_PROXIMA, BOTAO_SAIR_PAINEL, ALLEGRO_KEY_ENTER, ALLEGRO_KEY_ESCAPE);

                if (escolha == 1) resultado = FASE_CONCLUIDA;
                else if (escolha == 0) resultado = FASE_CONCLUIDA_MENU;
                else resultado = FASE_ABANDONADA;
            }
        }

        playerSoltarMouse(m);
        return resultado;
	}

	return FASE_ABANDONADA;
}

