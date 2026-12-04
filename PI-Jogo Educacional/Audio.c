#include <stdio.h>
#include <string.h>
#include "Audio.h"

ALLEGRO_SAMPLE* somPulo = NULL;
ALLEGRO_SAMPLE* somPuloCaida = NULL;
ALLEGRO_SAMPLE* somArma = NULL;
ALLEGRO_SAMPLE* somMorte = NULL;
ALLEGRO_SAMPLE* somPassou = NULL;

static ALLEGRO_AUDIO_STREAM* musica = NULL;
static char musicaAtual[64] = "";

//Procura o som em .ogg e, se não achar, em .mp3
static ALLEGRO_SAMPLE* carregarSom(const char* nome) {

    char arquivo[80];

    snprintf(arquivo, sizeof(arquivo), "%s.ogg", nome);
    ALLEGRO_SAMPLE* som = al_load_sample(arquivo);

    if (som == NULL) {
        snprintf(arquivo, sizeof(arquivo), "%s.mp3", nome);
        som = al_load_sample(arquivo);
    }
    return som;
}

void carregarAudio() {

    somPulo = al_load_sample("pulo.wav");
    somPuloCaida = al_load_sample("pulo_caida.wav");
    somArma = al_load_sample("arma.wav");
    somMorte = carregarSom("som_morte");
    somPassou = carregarSom("som_passou");
}

//Volume de 0 (mudo) a VOLUME_MAXIMO (o volume original dos sons)
static int volume = VOLUME_MAXIMO;

//Sem o arquivo de som (ou sem placa de som) o jogo continua, só que mudo
void tocarSom(ALLEGRO_SAMPLE* som) {
    if (som != NULL && volume > 0) al_play_sample(som, volume / (float)VOLUME_MAXIMO, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
}

//A música segue o mesmo volume da tela de configurações
static void musicaAjustarVolume(void) {
    if (musica != NULL) al_set_audio_stream_gain(musica, VOLUME_MUSICA * volume / (float)VOLUME_MAXIMO);
}

void audioMudarVolume(int quanto) {
    volume += quanto;
    if (volume < 0) volume = 0;
    if (volume > VOLUME_MAXIMO) volume = VOLUME_MAXIMO;
    musicaAjustarVolume();
}

//Troca a música de fundo. A música é lida aos poucos do arquivo (stream), sem carregar tudo na memória
void tocarMusica(const char* nome) {

    if (strcmp(nome, musicaAtual) == 0) return;      //já está tocando

    if (musica != NULL) {
        al_destroy_audio_stream(musica);
        musica = NULL;
    }

    snprintf(musicaAtual, sizeof(musicaAtual), "%s", nome);

    char arquivo[80];

    snprintf(arquivo, sizeof(arquivo), "%s.ogg", nome);
    musica = al_load_audio_stream(arquivo, 4, 2048);

    if (musica == NULL) {
        snprintf(arquivo, sizeof(arquivo), "%s.mp3", nome);
        musica = al_load_audio_stream(arquivo, 4, 2048);
    }

    if (musica == NULL) return;          //sem o arquivo o jogo continua, sem música

    al_set_audio_stream_playmode(musica, ALLEGRO_PLAYMODE_LOOP);
    al_attach_audio_stream_to_mixer(musica, al_get_default_mixer());
    musicaAjustarVolume();
}

const char* musicaDaFase(int fase) {
    return fase % 2 == 1 ? "musica_fase_1" : "musica_fase_2";
}

int audioVolume(void) {
    return volume;
}

void liberarAudio() {

    if (somPulo != NULL) al_destroy_sample(somPulo);
    if (somPuloCaida != NULL) al_destroy_sample(somPuloCaida);
    if (somArma != NULL) al_destroy_sample(somArma);
    if (somMorte != NULL) al_destroy_sample(somMorte);
    if (somPassou != NULL) al_destroy_sample(somPassou);
    if (musica != NULL) al_destroy_audio_stream(musica);
}
