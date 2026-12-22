#ifndef UPDATE_H
#define UPDATE_H

#include <stdbool.h>

// O que fazer com a fase no meio do fade
enum REINICIO {
    REINICIO_NENHUM,        // So troca de tela
    REINICIO_JOGO,          // Novo jogo: volta para a primeira fase
    REINICIO_CHECKPOINT,    // Renasce no ultimo checkpoint ativado da fase atual
    REINICIO_PROXIMA_FASE   // Carrega a fase seguinte
};

void update_game();

// Transicao de estado com fade
void trocar_estado (int novo_estado, int reinicio);
bool transicao_ativa();

// Proximidade para interacao (tecla E)
bool perto_do_npc();
bool perto_da_porta();

#endif
