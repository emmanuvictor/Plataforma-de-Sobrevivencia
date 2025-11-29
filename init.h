#ifndef INIT_H
#define INIT_H

#include <stdbool.h>

// Prototipos das funcoes 'init.c"
bool init_allegro_systems();
bool load_all_assets();
void init_game_positions();
void shutdown_game();

#endif