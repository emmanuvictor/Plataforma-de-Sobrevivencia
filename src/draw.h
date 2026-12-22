#ifndef DRAW_H
#define DRAW_H

#include <stdbool.h>

void draw_game();
void draw_world();
bool salvar_mapa_fase (const char *prefixo); // Gera <prefixo>.png (fase inteira) e <prefixo>_N.png (pedacos)

#endif