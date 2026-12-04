#ifndef AUDIO_H
#define AUDIO_H

#include <allegro5/allegro_audio.h>

extern ALLEGRO_SAMPLE* somPulo;
extern ALLEGRO_SAMPLE* somPuloCaida;
extern ALLEGRO_SAMPLE* somArma;
extern ALLEGRO_SAMPLE* somMorte;        // o humano morreu (Life Lost)
extern ALLEGRO_SAMPLE* somPassou;       // passou de fase (Move Deleted)

//Músicas de fundo: nome do arquivo sem a extensão (procura .ogg e depois .mp3)
#define MUSICA_MENU "musica_menu"       // menu inicial (Poké Radar)
#define VOLUME_MUSICA 0.5f              // a música fica mais baixa que os efeitos

void tocarMusica(const char* nome);     // repete sem parar; se já estiver tocando, continua de onde está
const char* musicaDaFase(int fase);     // fase ímpar: Champion Cynthia; fase par: Battle Legendary

void carregarAudio();
void tocarSom(ALLEGRO_SAMPLE* som);

#define VOLUME_MAXIMO 8         //uma luz da tela de configurações para cada nível
void audioMudarVolume(int quanto);  //+1 aumenta, -1 diminui (fica entre 0 e VOLUME_MAXIMO)
int audioVolume(void);
void liberarAudio();

#endif