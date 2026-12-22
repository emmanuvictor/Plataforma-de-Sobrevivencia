#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

// --- Efeitos Sonoros ---
enum SOM {
    SOM_PULO,
    SOM_DANO,
    SOM_INIMIGO,
    SOM_ITEM,
    SOM_CURA,
    SOM_DESMORONAR,
    SOM_MENU_MOVER,
    SOM_MENU_CONFIRMAR,
    SOM_DIALOGO,
    SOM_VITORIA,
    SOM_GAME_OVER,
    SOM_CHECKPOINT,
    SOM_TOTAL
};

// --- Musicas (loop) ---
enum MUSICA {
    MUSICA_NENHUMA = -1,
    MUSICA_MENU,
    MUSICA_CASTELO,
    MUSICA_TOTAL
};

// --- Volume (niveis de 0 a VOLUME_NIVEIS) ---
#define VOLUME_NIVEIS 10
#define ARQUIVO_CONFIG "config.txt"

// Prototipos das funcoes 'audio.c'
bool init_audio();          // Falhar nao impede o jogo (fica sem som)
void load_audio_assets();   // Arquivos ausentes sao ignorados
void tocar_som (int som);
void tocar_musica (int musica);
void atualizar_musica();    // Escolhe a musica conforme o estado do jogo
void alternar_mudo();
void shutdown_audio();

// Configuracoes de volume (salvas automaticamente em ARQUIVO_CONFIG)
int obter_volume_musica();
int obter_volume_efeitos();
bool som_mudo();
void definir_volume_musica (int nivel);
void definir_volume_efeitos (int nivel);

#endif
