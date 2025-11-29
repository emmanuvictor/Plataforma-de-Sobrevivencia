#ifndef INIT_H
#define INIT_H

#include <stdbool.h>

// Prototipos das funcoes 'init.c"
bool init_allegro_systems();
bool load_all_assets();
void criar_inimigo (float x, float y, float velocidade, float min_x, float max_x, int tipo);
void carregar_inimigos_arquivo (const char *caminho);
void init_game_positions();
void shutdown_game();

#endif