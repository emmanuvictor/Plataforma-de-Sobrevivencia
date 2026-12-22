#include "game_state.h" 
#include "init.h"
#include "input.h"
#include "update.h"
#include "draw.h"
#include "fase.h"
#include <string.h>

int main(int argc, char **argv) {

    // 1. Inicializa Allegro e Carrega Assets
    if (!init_allegro_systems()) {
        return -1;
    }
    if (!load_all_assets()) {
        shutdown_game();
        return -1;
    }

    // 1.1. Ferramenta: 'jogo --mapa [arquivo da fase]' salva a imagem da fase e sai
    if (argc > 1 && strcmp (argv[1], "--mapa") == 0) {
        const char *caminho = (argc > 2) ? argv[2] : FASE_INICIAL;
        bool ok = iniciar_fase (caminho) && al_make_directory ("mapas") && salvar_mapa_fase ("mapas/mapa_fase");
        shutdown_game();
        return ok ? 0 : -1;
    }

    // 2. Carrega a primeira fase
    if (!iniciar_novo_jogo()) {
        shutdown_game();
        return -1;
    }

    // 3. Inicia o Jogo
    bool running = true;
    bool redraw = false;
    
    al_start_timer(timer);

    // 4. O LACO DE JOGO
    while (running) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(fila_eventos, &evento);

        // Define o processamento de input
        handle_input(&evento, &running);

        // Define a logica (Cerebro)
        if (evento.type == ALLEGRO_EVENT_TIMER) {
            update_game();
            redraw = true;
        }

        // Define o desenho (Pincel)
        if (redraw && al_is_event_queue_empty(fila_eventos)) {
            redraw = false;
            draw_game();
        }
    }

    // 5. Limpa tudo
    shutdown_game();
    
    return 0;
}