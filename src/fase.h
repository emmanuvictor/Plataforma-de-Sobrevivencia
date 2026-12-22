#ifndef FASE_H
#define FASE_H

#include <stdbool.h>

#define FASE_INICIAL "fases/fase1.txt"

// Prototipos das funcoes 'fase.c'
bool carregar_fase_atual();     // (Re)carrega o arquivo da fase atual
bool iniciar_novo_jogo();       // Volta para a primeira fase
bool iniciar_fase (const char *caminho); // Comeca direto em uma fase (usado pelo --mapa)
bool tem_proxima_fase();
bool avancar_fase();            // Carrega a fase indicada por 'proxima'
void liberar_fase();            // Libera o fundo carregado pela fase

#endif
