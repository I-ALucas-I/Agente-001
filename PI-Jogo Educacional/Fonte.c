#include "Fonte.h"
#include <allegro5/allegro_primitives.h>
#include <string.h>

//Desenho de cada letra: 11 linhas de 5 pixels. Cada número é uma linha
//(16 = pixel da esquerda ... 1 = pixel da direita)
typedef struct {

    int codigo;                         // número da letra no Unicode
    unsigned char linhas[FONTE_ALTURA];

} Letra;

static const Letra LETRAS[] = {
    {  32, {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 } },   //  
    {  33, {  0,  0,  4,  4,  4,  4,  4,  0,  4,  0,  0 } },   // !
    {  34, {  0,  0, 10, 10,  0,  0,  0,  0,  0,  0,  0 } },   // "
    {  35, {  0,  0, 10, 10, 31, 10, 31, 10, 10,  0,  0 } },   // #
    {  36, {  0,  0,  4, 15, 20, 14,  5, 30,  4,  0,  0 } },   // $
    {  37, {  0,  0, 25, 26,  2,  4,  8, 11, 19,  0,  0 } },   // %
    {  38, {  0,  0, 12, 18, 20,  8, 21, 18, 13,  0,  0 } },   // &
    {  39, {  0,  0,  4,  4,  0,  0,  0,  0,  0,  0,  0 } },   // '
    {  40, {  0,  0,  2,  4,  8,  8,  8,  4,  2,  0,  0 } },   // (
    {  41, {  0,  0,  8,  4,  2,  2,  2,  4,  8,  0,  0 } },   // )
    {  42, {  0,  0,  0,  4, 21, 14, 21,  4,  0,  0,  0 } },   // *
    {  43, {  0,  0,  0,  4,  4, 31,  4,  4,  0,  0,  0 } },   // +
    {  44, {  0,  0,  0,  0,  0,  0,  0,  6,  6,  4,  8 } },   // ,
    {  45, {  0,  0,  0,  0,  0, 14,  0,  0,  0,  0,  0 } },   // -
    {  46, {  0,  0,  0,  0,  0,  0,  0, 12, 12,  0,  0 } },   // .
    {  47, {  0,  0,  1,  1,  2,  4,  8, 16, 16,  0,  0 } },   // /
    {  48, {  0,  0, 14, 17, 19, 21, 25, 17, 14,  0,  0 } },   // 0
    {  49, {  0,  0,  4, 12,  4,  4,  4,  4, 14,  0,  0 } },   // 1
    {  50, {  0,  0, 14, 17,  1,  2,  4,  8, 31,  0,  0 } },   // 2
    {  51, {  0,  0, 30,  1,  1, 14,  1,  1, 30,  0,  0 } },   // 3
    {  52, {  0,  0,  2,  6, 10, 18, 31,  2,  2,  0,  0 } },   // 4
    {  53, {  0,  0, 31, 16, 30,  1,  1, 17, 14,  0,  0 } },   // 5
    {  54, {  0,  0,  6,  8, 16, 30, 17, 17, 14,  0,  0 } },   // 6
    {  55, {  0,  0, 31,  1,  2,  4,  8,  8,  8,  0,  0 } },   // 7
    {  56, {  0,  0, 14, 17, 17, 14, 17, 17, 14,  0,  0 } },   // 8
    {  57, {  0,  0, 14, 17, 17, 15,  1,  2, 12,  0,  0 } },   // 9
    {  58, {  0,  0,  0, 12, 12,  0, 12, 12,  0,  0,  0 } },   // :
    {  59, {  0,  0,  0,  6,  6,  0,  6,  6,  4,  8,  0 } },   // ;
    {  60, {  0,  0,  2,  4,  8, 16,  8,  4,  2,  0,  0 } },   // <
    {  61, {  0,  0,  0,  0, 31,  0, 31,  0,  0,  0,  0 } },   // =
    {  62, {  0,  0,  8,  4,  2,  1,  2,  4,  8,  0,  0 } },   // >
    {  63, {  0,  0, 14, 17,  1,  2,  4,  0,  4,  0,  0 } },   // ?
    {  64, {  0,  0, 14, 17, 23, 21, 23, 16, 14,  0,  0 } },   // @
    {  65, {  0,  0, 14, 17, 17, 31, 17, 17, 17,  0,  0 } },   // A
    {  66, {  0,  0, 30, 17, 17, 30, 17, 17, 30,  0,  0 } },   // B
    {  67, {  0,  0, 14, 17, 16, 16, 16, 17, 14,  0,  0 } },   // C
    {  68, {  0,  0, 28, 18, 17, 17, 17, 18, 28,  0,  0 } },   // D
    {  69, {  0,  0, 31, 16, 16, 30, 16, 16, 31,  0,  0 } },   // E
    {  70, {  0,  0, 31, 16, 16, 30, 16, 16, 16,  0,  0 } },   // F
    {  71, {  0,  0, 14, 17, 16, 23, 17, 17, 15,  0,  0 } },   // G
    {  72, {  0,  0, 17, 17, 17, 31, 17, 17, 17,  0,  0 } },   // H
    {  73, {  0,  0, 14,  4,  4,  4,  4,  4, 14,  0,  0 } },   // I
    {  74, {  0,  0,  7,  2,  2,  2,  2, 18, 12,  0,  0 } },   // J
    {  75, {  0,  0, 17, 18, 20, 24, 20, 18, 17,  0,  0 } },   // K
    {  76, {  0,  0, 16, 16, 16, 16, 16, 16, 31,  0,  0 } },   // L
    {  77, {  0,  0, 17, 27, 21, 21, 17, 17, 17,  0,  0 } },   // M
    {  78, {  0,  0, 17, 17, 25, 21, 19, 17, 17,  0,  0 } },   // N
    {  79, {  0,  0, 14, 17, 17, 17, 17, 17, 14,  0,  0 } },   // O
    {  80, {  0,  0, 30, 17, 17, 30, 16, 16, 16,  0,  0 } },   // P
    {  81, {  0,  0, 14, 17, 17, 17, 21, 18, 13,  0,  0 } },   // Q
    {  82, {  0,  0, 30, 17, 17, 30, 20, 18, 17,  0,  0 } },   // R
    {  83, {  0,  0, 15, 16, 16, 14,  1,  1, 30,  0,  0 } },   // S
    {  84, {  0,  0, 31,  4,  4,  4,  4,  4,  4,  0,  0 } },   // T
    {  85, {  0,  0, 17, 17, 17, 17, 17, 17, 14,  0,  0 } },   // U
    {  86, {  0,  0, 17, 17, 17, 17, 17, 10,  4,  0,  0 } },   // V
    {  87, {  0,  0, 17, 17, 17, 21, 21, 21, 10,  0,  0 } },   // W
    {  88, {  0,  0, 17, 17, 10,  4, 10, 17, 17,  0,  0 } },   // X
    {  89, {  0,  0, 17, 17, 10,  4,  4,  4,  4,  0,  0 } },   // Y
    {  90, {  0,  0, 31,  1,  2,  4,  8, 16, 31,  0,  0 } },   // Z
    {  91, {  0,  0, 14,  8,  8,  8,  8,  8, 14,  0,  0 } },   // [
    {  92, {  0,  0, 16, 16,  8,  4,  2,  1,  1,  0,  0 } },   // barra invertida
    {  93, {  0,  0, 14,  2,  2,  2,  2,  2, 14,  0,  0 } },   // ]
    {  94, {  0,  0,  4, 10, 17,  0,  0,  0,  0,  0,  0 } },   // ^
    {  95, {  0,  0,  0,  0,  0,  0,  0,  0, 31,  0,  0 } },   // _
    {  96, {  0,  0,  8,  4,  0,  0,  0,  0,  0,  0,  0 } },   // `
    {  97, {  0,  0,  0,  0, 14,  1, 15, 17, 15,  0,  0 } },   // a
    {  98, {  0,  0, 16, 16, 30, 17, 17, 17, 30,  0,  0 } },   // b
    {  99, {  0,  0,  0,  0, 14, 16, 16, 17, 14,  0,  0 } },   // c
    { 100, {  0,  0,  1,  1, 15, 17, 17, 17, 15,  0,  0 } },   // d
    { 101, {  0,  0,  0,  0, 14, 17, 31, 16, 14,  0,  0 } },   // e
    { 102, {  0,  0,  6,  9,  8, 28,  8,  8,  8,  0,  0 } },   // f
    { 103, {  0,  0,  0,  0, 15, 17, 17, 17, 15,  1, 14 } },   // g
    { 104, {  0,  0, 16, 16, 30, 17, 17, 17, 17,  0,  0 } },   // h
    { 105, {  0,  0,  4,  0, 12,  4,  4,  4, 14,  0,  0 } },   // i
    { 106, {  0,  0,  2,  0,  6,  2,  2,  2,  2, 18, 12 } },   // j
    { 107, {  0,  0, 16, 16, 18, 20, 24, 20, 18,  0,  0 } },   // k
    { 108, {  0,  0, 12,  4,  4,  4,  4,  4, 14,  0,  0 } },   // l
    { 109, {  0,  0,  0,  0, 26, 21, 21, 21, 21,  0,  0 } },   // m
    { 110, {  0,  0,  0,  0, 30, 17, 17, 17, 17,  0,  0 } },   // n
    { 111, {  0,  0,  0,  0, 14, 17, 17, 17, 14,  0,  0 } },   // o
    { 112, {  0,  0,  0,  0, 30, 17, 17, 17, 30, 16, 16 } },   // p
    { 113, {  0,  0,  0,  0, 15, 17, 17, 17, 15,  1,  1 } },   // q
    { 114, {  0,  0,  0,  0, 22, 25, 16, 16, 16,  0,  0 } },   // r
    { 115, {  0,  0,  0,  0, 15, 16, 14,  1, 30,  0,  0 } },   // s
    { 116, {  0,  0,  8,  8, 28,  8,  8,  9,  6,  0,  0 } },   // t
    { 117, {  0,  0,  0,  0, 17, 17, 17, 19, 13,  0,  0 } },   // u
    { 118, {  0,  0,  0,  0, 17, 17, 17, 10,  4,  0,  0 } },   // v
    { 119, {  0,  0,  0,  0, 17, 17, 21, 21, 10,  0,  0 } },   // w
    { 120, {  0,  0,  0,  0, 17, 10,  4, 10, 17,  0,  0 } },   // x
    { 121, {  0,  0,  0,  0, 17, 17, 17, 17, 15,  1, 14 } },   // y
    { 122, {  0,  0,  0,  0, 31,  2,  4,  8, 31,  0,  0 } },   // z
    { 123, {  0,  0,  3,  4,  4,  8,  4,  4,  3,  0,  0 } },   // {
    { 124, {  0,  0,  4,  4,  4,  4,  4,  4,  4,  0,  0 } },   // |
    { 125, {  0,  0, 24,  4,  4,  2,  4,  4, 24,  0,  0 } },   // }
    { 126, {  0,  0,  0,  0,  8, 21,  2,  0,  0,  0,  0 } },   // ~
    { 183, {  0,  0,  0,  0,  0,  4,  0,  0,  0,  0,  0 } },   // ·
    { 192, {  8,  4, 14, 17, 17, 31, 17, 17, 17,  0,  0 } },   // À
    { 193, {  2,  4, 14, 17, 17, 31, 17, 17, 17,  0,  0 } },   // Á
    { 194, {  4, 10, 14, 17, 17, 31, 17, 17, 17,  0,  0 } },   // Â
    { 195, {  9, 22, 14, 17, 17, 31, 17, 17, 17,  0,  0 } },   // Ã
    { 199, {  0,  0, 14, 17, 16, 16, 16, 17, 14,  4, 12 } },   // Ç
    { 201, {  2,  4, 31, 16, 16, 30, 16, 16, 31,  0,  0 } },   // É
    { 202, {  4, 10, 31, 16, 16, 30, 16, 16, 31,  0,  0 } },   // Ê
    { 205, {  2,  4, 14,  4,  4,  4,  4,  4, 14,  0,  0 } },   // Í
    { 211, {  2,  4, 14, 17, 17, 17, 17, 17, 14,  0,  0 } },   // Ó
    { 212, {  4, 10, 14, 17, 17, 17, 17, 17, 14,  0,  0 } },   // Ô
    { 213, {  9, 22, 14, 17, 17, 17, 17, 17, 14,  0,  0 } },   // Õ
    { 218, {  2,  4, 17, 17, 17, 17, 17, 17, 14,  0,  0 } },   // Ú
    { 224, {  0,  0,  8,  4, 14,  1, 15, 17, 15,  0,  0 } },   // à
    { 225, {  0,  0,  2,  4, 14,  1, 15, 17, 15,  0,  0 } },   // á
    { 226, {  0,  0,  4, 10, 14,  1, 15, 17, 15,  0,  0 } },   // â
    { 227, {  0,  0,  9, 22, 14,  1, 15, 17, 15,  0,  0 } },   // ã
    { 231, {  0,  0,  0,  0, 14, 16, 16, 17, 14,  4, 12 } },   // ç
    { 233, {  0,  0,  2,  4, 14, 17, 31, 16, 14,  0,  0 } },   // é
    { 234, {  0,  0,  4, 10, 14, 17, 31, 16, 14,  0,  0 } },   // ê
    { 237, {  0,  0,  2,  4, 12,  4,  4,  4, 14,  0,  0 } },   // í
    { 243, {  0,  0,  2,  4, 14, 17, 17, 17, 14,  0,  0 } },   // ó
    { 244, {  0,  0,  4, 10, 14, 17, 17, 17, 14,  0,  0 } },   // ô
    { 245, {  0,  0,  9, 22, 14, 17, 17, 17, 14,  0,  0 } },   // õ
    { 250, {  0,  0,  2,  4, 17, 17, 17, 19, 13,  0,  0 } },   // ú
};

#define QUANTAS_LETRAS ((int)(sizeof(LETRAS) / sizeof(LETRAS[0])))
#define COLUNAS 16

static ALLEGRO_BITMAP* folha = 0;
static int posicao[256];                // código -> posição na folha (-1 = não tem)

bool fonteIniciar(void) {

    int linhas = (QUANTAS_LETRAS + COLUNAS - 1) / COLUNAS;

    folha = al_create_bitmap(COLUNAS * FONTE_LARGURA, linhas * FONTE_ALTURA);
    if (folha == 0) return false;

    ALLEGRO_BITMAP* anterior = al_get_target_bitmap();

    al_set_target_bitmap(folha);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));

    for (int i = 0; i < 256; i++) posicao[i] = -1;

    for (int i = 0; i < QUANTAS_LETRAS; i++) {
        int x = (i % COLUNAS) * FONTE_LARGURA;
        int y = (i / COLUNAS) * FONTE_ALTURA;

        for (int l = 0; l < FONTE_ALTURA; l++) {
            for (int c = 0; c < 5; c++) {
                if (LETRAS[i].linhas[l] & (16 >> c)) {
                    al_draw_filled_rectangle(x + c, y + l, x + c + 1, y + l + 1, al_map_rgb(255, 255, 255));
                }
            }
        }

        posicao[LETRAS[i].codigo] = i;
    }

    al_set_target_bitmap(anterior);
    return true;
}

void fonteFechar(void) {
    if (folha != 0) al_destroy_bitmap(folha);
    folha = 0;
}

//Lê uma letra e avança o ponteiro. Aceita o texto em UTF-8 e também em
//Latin-1 (o Visual Studio pode guardar os acentos de qualquer um dos dois jeitos)
static int proximaLetra(const char** texto) {

    const unsigned char* t = (const unsigned char*)*texto;

    if (t[0] >= 0xC2 && t[0] <= 0xC3 && t[1] >= 0x80 && t[1] <= 0xBF) {
        *texto += 2;
        return ((t[0] & 0x1F) << 6) | (t[1] & 0x3F);
    }

    *texto += 1;
    return t[0];
}

static int quantasLetras(const char* texto, int bytes) {
    const char* fim = texto + bytes;
    int n = 0;

    while (texto < fim && *texto != 0) {
        proximaLetra(&texto);
        n++;
    }
    return n;
}

int textoLargura(const char* texto, int escala) {
    return quantasLetras(texto, (int)strlen(texto)) * FONTE_LARGURA * escala;
}

//Desenha só os primeiros "bytes" do texto
static void desenharTrecho(const char* texto, int bytes, float x, float y, int escala, ALLEGRO_COLOR cor) {

    if (folha == 0) return;

    const char* fim = texto + bytes;

    al_hold_bitmap_drawing(true);

    while (texto < fim && *texto != 0) {
        int codigo = proximaLetra(&texto);
        int i = codigo < 256 ? posicao[codigo] : -1;

        if (i < 0) i = posicao['?'];

        al_draw_tinted_scaled_bitmap(folha, cor,
            (i % COLUNAS) * FONTE_LARGURA, (i / COLUNAS) * FONTE_ALTURA, FONTE_LARGURA, FONTE_ALTURA,
            x, y, FONTE_LARGURA * escala, FONTE_ALTURA * escala, 0);

        x += FONTE_LARGURA * escala;
    }

    al_hold_bitmap_drawing(false);
}

void textoDraw(const char* texto, float x, float y, int escala, ALLEGRO_COLOR cor) {
    desenharTrecho(texto, (int)strlen(texto), x, y, escala, cor);
}

void textoSombra(const char* texto, float x, float y, int escala, ALLEGRO_COLOR cor) {
    textoDraw(texto, x + escala, y + escala, escala, al_map_rgb(0, 0, 0));
    textoDraw(texto, x, y, escala, cor);
}

void textoCentro(const char* texto, float meioX, float y, int escala, ALLEGRO_COLOR cor) {
    textoSombra(texto, meioX - textoLargura(texto, escala) / 2, y, escala, cor);
}

int textoCaixa(const char* texto, float x, float y, int largura, int escala, ALLEGRO_COLOR cor) {

    int cabem = largura / (FONTE_LARGURA * escala);
    int linhas = 0;

    while (*texto != 0 && cabem > 0) {

        //Avança letra por letra e lembra do último espaço
        const char* t = texto;
        const char* espaco = 0;
        int n = 0;

        while (*t != 0 && n < cabem) {
            if (*t == ' ') espaco = t;
            proximaLetra(&t);
            n++;
        }

        if (*t != 0 && *t != ' ' && espaco != 0) t = espaco;    //não corta palavras

        desenharTrecho(texto, (int)(t - texto), x, y + linhas * (FONTE_ALTURA + 1) * escala, escala, cor);
        linhas++;

        texto = t;
        while (*texto == ' ') texto++;
    }

    return linhas;
}
