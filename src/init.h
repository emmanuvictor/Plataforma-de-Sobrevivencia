#ifndef INIT_H
#define INIT_H

#include <stdbool.h>
#include "game_state.h"

// Prototipos das funcoes 'init.c"
bool init_allegro_systems();
bool load_all_assets();
bool init_game_positions();     // Zera o estado e (re)carrega a fase atual
void salvar_progresso_checkpoint();
void reiniciar_no_checkpoint();
void shutdown_game();

// Criacao de entidades (usadas pelo leitor de fases)
void criar_inimigo (float x, float y, float velocidade, float min_x, float max_x, int tipo, ALLEGRO_BITMAP *img);
void criar_plataforma (float x, float y, ALLEGRO_BITMAP *img);
void criar_plataforma_quebravel (float x, float y, ALLEGRO_BITMAP *img);
void criar_espinho (float x, float y);
void criar_checkpoint (float x);

#endif
