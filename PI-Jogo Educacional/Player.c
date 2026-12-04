#include "Player.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/keyboard.h>
#include <allegro5/mouse.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "Audio.h"
#include "Objetos.h"

//Um corpo morreu (inimigo, laser ou bala). Se era o corpo em uso, passa para o próximo
void playerMorrer(Player p[], int quantos, int i, int* pa) {

    if (p[i].active == false || p[i].virouBloco == true || p[i].protegido == true || p[i].carregado == true) return;

    p[i].used = true;
    p[i].inUse = false;
    p[i].active = false;
    p[i].exec.rodando = false;

    if (i == *pa && i < quantos - 1) {

        (*pa)++;

        p[*pa].active = true;
        p[*pa].inUse = true;

        //O robô novo ainda será levado para o nascimento: até lá nada o atinge
        if (*pa != quantos - 1) p[*pa].protegido = true;
    }
};

void playerMove(Player* p, ALLEGRO_EVENT event) {
    if (p->inUse == true) {

        if (event.type == ALLEGRO_EVENT_KEY_DOWN) {
            if (event.keyboard.keycode == ALLEGRO_KEY_W && p->standing == true) {
                p->keyboard.w_pressed = true;
                p->velY = -16;
                p->standing = false;
                
                tocarSom(somPulo);
            }
            if (event.keyboard.keycode == ALLEGRO_KEY_A && p->keyboard.a_pressed == false) {
                p->keyboard.a_pressed = true;
            }
            if (event.keyboard.keycode == ALLEGRO_KEY_D && p->keyboard.d_pressed == false) {
                p->keyboard.d_pressed = true;
            }
        }

        if (event.type == ALLEGRO_EVENT_KEY_UP) {
            if (event.keyboard.keycode == ALLEGRO_KEY_W) {
                p->keyboard.w_pressed = false;

                if (p->velY < 0) {
                    p->velY *= 0.5;
                }
            }
            if (event.keyboard.keycode == ALLEGRO_KEY_A) {
                p->keyboard.a_pressed = false;
            }
            if (event.keyboard.keycode == ALLEGRO_KEY_D) {
                p->keyboard.d_pressed = false;
            }
        }

    }

    // Movimento e gravidade valem para todos os corpos presentes na tela.
    // No corpo abandonado, quem "aperta as teclas" é o programa (playerCodigo).
    if (event.type == ALLEGRO_EVENT_TIMER && p->active == true && p->virouBloco == false && p->carregado == false) {
        if (p->keyboard.d_pressed == true) p->x += p->velocidade;
        if (p->keyboard.a_pressed == true) p->x -= p->velocidade;

        p->velY += 1;

        p->y += p->velY;

        // O corpo abandonado não sai da tela
        if (p->inUse == false && p->x > 1080 - 36) p->x = 1080 - 36;
    }
};

void playerSoltarTeclas(Player* p) {
    p->keyboard.a_pressed = false;
    p->keyboard.d_pressed = false;
    p->keyboard.w_pressed = false;
};

//Faz o corpo abandonado andar "apertando as teclas" dele. Quem move é o playerMove
static void playerMovimento(Player* p, int alvoX) {

    int direcao = 0;

    if (p->mov.pulando == true) {
        direcao = p->mov.movX;
    }
    else if (p->mov.restante > 0) {

        if (p->mov.restante >= p->velocidade) {
            direcao = p->mov.movX;
            p->mov.restante -= p->velocidade;
        }
        else {      //sobrou menos que um passo (acontece no Inverter)
            p->x += p->mov.movX * p->mov.restante;
            p->mov.restante = 0;
        }
    }
    else if (p->mov.seguindo == true) {

        //Anda até ficar perto do corpo em uso
        if (alvoX - p->x > 40) direcao = 1;
        if (alvoX - p->x < -40) direcao = -1;
    }

    p->keyboard.d_pressed = direcao > 0;
    p->keyboard.a_pressed = direcao < 0;

    if (direcao > 0) p->olhar = 1;
    if (direcao < 0) p->olhar = 0;
}

// Executa o programa de um corpo abandonado
void playerCodigo(Player* p, Cenario* c, int alvoX, ALLEGRO_EVENT event) {

    if (event.type != ALLEGRO_EVENT_TIMER) return;
    if (p->active == false || p->inUse == true || p->virouBloco == true || p->carregado == true) return;

    //O pulo acaba quando o corpo volta ao chão
    if (p->mov.pulando == true && p->standing == true) {
        p->mov.pulando = false;
        playerSoltarTeclas(p);
    }

    //Sensores usados pelo se e pelo enquanto

    int dirX = (p->keyboard.d_pressed == true) - (p->keyboard.a_pressed == true);
    int dirY = 0;
    if (p->standing == false && p->velY < 0) dirY = -1;
    if (p->standing == false && p->velY > 1) dirY = 1;

    bool sensores[SENSOR_TOTAL];
    sensoresPreencher(sensores, dirX == 0 && dirY == 0, dirX, dirY, false, true,
        caminhoLivre(c, p->x, p->y, p->largura, p->altura * 2, p->olhar == 1 ? 1 : -1, 0, 0, 0));
    sensores[SENSOR_SOBRE_BOTAO] = cenarioSobreBotao(c, p->x, p->y, p->largura, p->altura * 2);

    Bloco* b = execucaoPasso(&p->exec, sensores);

    if (p->exec.interrompeu == true) {     //acabou o tempo de um "por" ou superaqueceu
        p->mov.restante = 0;
        p->mov.movX = 0;
    }

    if (b != 0 && p->exec.emAcao == false) {    //começando um comando

        if (b->comando == COMANDO_TRANSFORMAR) {

            playerSoltarTeclas(p);
            memset(&p->mov, 0, sizeof(p->mov));
            p->velY = 0;
            p->x -= 3;              // o corpo tem 30 de largura e o bloco tem 36
            p->largura = 36;
            p->virouBloco = true;
            p->exec.rodando = false;    // um bloco não executa mais nada
            p->exec.tempoAviso = 0;
            return;
        }
        else if (b->comando == COMANDO_ANDAR && (b->direcao == DIRECAO_DIREITA || b->direcao == DIRECAO_ESQUERDA)) {

            int movX = b->direcao == DIRECAO_DIREITA ? 1 : -1;
            movimentoComecar(&p->mov, movX, 0, b->valor * 36, p->x, p->y);
            p->exec.emAcao = true;
        }
        else if (b->comando == COMANDO_PULAR) {

            if (p->standing == true) {      // só pula quando está no chão
                p->velY = -16;
                p->standing = false;
                p->mov.pulando = true;
                p->mov.seguindo = false;
                p->mov.restante = 0;
                p->mov.movX = 0;
                if (b->direcao == DIRECAO_DIREITA) p->mov.movX = 1;
                if (b->direcao == DIRECAO_ESQUERDA) p->mov.movX = -1;
                p->exec.emAcao = true;

                tocarSom(somPulo);
            }
        }
        else if (b->comando == COMANDO_PARAR) {

            p->mov.restante = 0;
            p->mov.movX = 0;
            p->mov.seguindo = false;
            execucaoProximo(&p->exec);
        }
        else if (b->comando == COMANDO_INVERTER) {

            //Volta para onde o último movimento começou; parado no começo, só vira
            if (movimentoInverter(&p->mov, p->x, p->y)) p->exec.emAcao = true;
            else {
                p->olhar = !p->olhar;
                execucaoProximo(&p->exec);
            }
        }
        else if (b->comando == COMANDO_SEGUIR) {

            p->mov.seguindo = true;
            p->mov.restante = 0;
            execucaoProximo(&p->exec);
        }
        else {
            execucaoAvisar(&p->exec, AVISO_IMPOSSIVEL);     // comando que um corpo não faz
            execucaoProximo(&p->exec);
        }
    }
    else if (b != 0 && p->mov.restante <= 0 && p->mov.pulando == false) {
        execucaoProximo(&p->exec);      // o comando terminou
    }

    playerMovimento(p, alvoX);
};

void playerSystem(Player p[], int quantos, int* pa, ALLEGRO_EVENT event) {

    if (p[*pa].inUse == true){

        if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_T && *pa != quantos - 1) {
            p[*pa].inUse = false;
            playerSoltarTeclas(&p[*pa]);    // senão o corpo abandonado continuaria andando
            execucaoReiniciar(&p[*pa].exec);
            memset(&p[*pa].mov, 0, sizeof(p[*pa].mov));

            if (p[*pa].inUse == false && *pa < quantos - 1) {

                (*pa)++;

                p[*pa].active = true;
                p[*pa].inUse = true;
            }
        }

        //Q: guarda o robô em uso e passa direto para o humano.
        //Esse robô e os que ainda não entraram ficam para as próximas telas
        if (event.type == ALLEGRO_EVENT_KEY_DOWN && event.keyboard.keycode == ALLEGRO_KEY_Q && *pa != quantos - 1) {
            playerSoltarTeclas(&p[*pa]);
            execucaoReiniciar(&p[*pa].exec);
            memset(&p[*pa].mov, 0, sizeof(p[*pa].mov));

            p[*pa].inUse = false;
            p[*pa].active = false;      //sai da tela. "used" continua false: não foi gasto

            *pa = quantos - 1;

            playerSoltarTeclas(&p[*pa]);
            p[*pa].active = true;
            p[*pa].inUse = true;
        }
    }

};

void playerDraw(Player p[], int quantos) {

    for (int i = 0; i < quantos; i++) {

        if (p[i].active == true) {

            // Parado: corpo transformado em bloco, ou abandonado que não está andando
            if (p[i].virouBloco == true || (p[i].inUse == false && p[i].keyboard.a_pressed == false && p[i].keyboard.d_pressed == false)) {

                //A largura de colisão NÃO muda aqui: o desenho parado tem 36 pixels,
                //então só é desenhado 3 pixels para a esquerda (para ficar centralizado)
                int desenhoX = p[i].x - 3;
                if (p[i].virouBloco == true) desenhoX = p[i].x;     // o bloco já tem 36

                if (i < quantos - 1) {
                    al_draw_bitmap_region(p[i].player, 0, 73, 36, 72, desenhoX, p[i].y, 0);
                }
                else {
                    al_draw_bitmap_region(p[i].player, 0, 0, 36, 72, desenhoX, p[i].y, 0);
                }

                if (p[i].virouBloco == true) {  // moldura roxa e branca = virou bloco
                    al_draw_rectangle(p[i].x, p[i].y, p[i].x + 36, p[i].y + 72, al_map_rgb(120, 60, 170), 5);
                    al_draw_rectangle(p[i].x, p[i].y, p[i].x + 36, p[i].y + 72, al_map_rgb(255, 255, 255), 1);
                }

            }
            else {

                if (p[i].standing == true) {
                 
                    if (p[i].keyboard.d_pressed == true && p[i].keyboard.a_pressed == false) p[i].quadro++;

                    if (p[i].keyboard.a_pressed == true && p[i].keyboard.d_pressed == false) p[i].quadro++;
                }
                if (p[i].quadro == 5) {

                    p[i].anima++;
                    p[i].quadro = 0;
                }

                if (p[i].anima > 5 || p[i].keyboard.d_pressed == false && p[i].keyboard.a_pressed == false) p[i].anima = 1;
                if (i < quantos - 1) {
                    if (p[i].olhar == 1)al_draw_bitmap_region(p[i].player, 7 + p[i].anima * 30, 73, 30, 72, p[i].x, p[i].y, 0);
                    else al_draw_bitmap_region(p[i].player, 7 + p[i].anima * 30, 73, 30, 72, p[i].x, p[i].y, ALLEGRO_FLIP_HORIZONTAL);
                }
                else {
                    if (p[i].olhar == 1)al_draw_bitmap_region(p[i].player, 7 + p[i].anima * 30, 0, 30, 72, p[i].x, p[i].y, 0);
                    else al_draw_bitmap_region(p[i].player, 7 + p[i].anima * 30, 0, 30, 72, p[i].x, p[i].y, ALLEGRO_FLIP_HORIZONTAL);
                }
            }

        }
    }
};

//Borda vermelha nos robôs abandonados (aparece com a tecla F)
void playerDestaque(Player p[], int quantos) {

    //quantos - 1: o último é o humano, que não é um robô
    for (int i = 0; i < quantos - 1; i++) {

        if (p[i].active == true && p[i].inUse == false) {

            int x = p[i].x - 3;
            if (p[i].virouBloco == true) x = p[i].x;

            al_draw_rectangle(x - 3, p[i].y - 3, x + 39, p[i].y + 75, al_map_rgb(230, 40, 40), 3);
        }
    }
};

void gun(Mouse* m, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Player* p, ALLEGRO_EVENT event) {

    if (event.type == ALLEGRO_EVENT_TIMER) {

        if (m->mouseX >= p->x + (p->largura / 2)) p->olhar = 1;
        else p->olhar = 0;
    }

    if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        if (event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT && m->mouse.b_left == false) {
            m->mouse.b_left = true;
        }
        if (event.mouse.button == ALLEGRO_MOUSE_BUTTON_RIGHT && m->mouse.b_right == false) {
            m->mouse.b_right = true;
        }
    }

    if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
        if (event.mouse.button == ALLEGRO_MOUSE_BUTTON_LEFT && m->mouse.b_left == true) {
            m->mouse.b_left = false;

            for (int i = 0; i < left_quantos; i++) {

                if (left_s[i].leftActive == false) {

                    left_s[i].leftShotX = m->gunX + cos(m->angle) * 25;
                    left_s[i].leftShotY = m->gunY + sin(m->angle) * 25;

                    float leftShotAngle = atan2(m->mouseY - left_s[i].leftShotY, m->mouseX - left_s[i].leftShotX);

                    left_s[i].leftShotSpdX = cos(leftShotAngle) * 25;
                    left_s[i].leftShotSpdY = sin(leftShotAngle) * 25;

                    left_s[i].leftActive = true;
                    tocarSom(somArma);

                    break;
                }
            }
        }
        if (event.mouse.button == ALLEGRO_MOUSE_BUTTON_RIGHT && m->mouse.b_right == true) {
            m->mouse.b_right = false;

            for (int i = 0; i < right_quantos; i++) {

                if (right_s[i].rightActive == false) {

                    right_s[i].rightShotX = m->gunX + cos(m->angle) * 25;
                    right_s[i].rightShotY = m->gunY + sin(m->angle) * 25;

                    float rightShotAngle = atan2(m->mouseY - right_s[i].rightShotY, m->mouseX - right_s[i].rightShotX);

                    right_s[i].rightShotSpdX = cos(rightShotAngle) * 25;
                    right_s[i].rightShotSpdY = sin(rightShotAngle) * 25;

                    right_s[i].rightActive = true;
                    tocarSom(somArma);

                    break;
                }
            }
        }
    }

    if (event.type == ALLEGRO_EVENT_MOUSE_AXES) {
        m->mouseX = event.mouse.x;
        m->mouseY = event.mouse.y;
    }

    m->angle = atan2(m->mouseY - (p->y + p->altura - 2), m->mouseX - (p->x + (p->largura / 3) * 1.5));

    if(p->olhar == 1) m->gunX = (p->x + (p->largura / 3) * 1);
    else m->gunX = (p->x + (p->largura / 3) * 2);
    m->gunY = p->y + p->altura - 2;

};

void shot(Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, ALLEGRO_EVENT event) {
    
    for (int i = 0; i < left_quantos; i++) {
        if(left_s[i].leftActive == true && left_s[i].leftUsed == false){
            if (event.type == ALLEGRO_EVENT_TIMER) {
                left_s[i].leftShotX += left_s[i].leftShotSpdX;
                left_s[i].leftShotY += left_s[i].leftShotSpdY;

            }
        }
    }

    for (int i = 0; i < right_quantos; i++) {
        if (right_s[i].rightActive == true && right_s[i].rightUsed == false) {
            if (event.type == ALLEGRO_EVENT_TIMER) {
                right_s[i].rightShotX += right_s[i].rightShotSpdX;
                right_s[i].rightShotY += right_s[i].rightShotSpdY;

            }
        }
    }
};

void gunDraw(Mouse* m, Shot* left_s, int left_quantos, Shot* right_s, int right_quantos, Player* p) {

    al_draw_rotated_bitmap(p->gun, 4, 5, m->gunX, m->gunY , m->angle, 0);

    al_draw_bitmap_region(p->player, 16, 146, 15, 15, m->mouseX - 8, m->mouseY - 8, 0);

    for (int i = 0; i < left_quantos; i++) {
        if (left_s[i].leftActive == true && left_s[i].leftUsed == false) {
            al_draw_bitmap_region(p->player, 0, 162, 15, 15, left_s[i].leftShotX - 8, left_s[i].leftShotY - 8, 0);
        }
    }

    for (int i = 0; i < right_quantos; i++) {
        if (right_s[i].rightActive == true && right_s[i].rightUsed == false) {
            al_draw_bitmap_region(p->player, 0, 146, 15, 15, right_s[i].rightShotX - 8, right_s[i].rightShotY - 8, 0);
        }
    }
};
