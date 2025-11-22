#include "game_state.h" 
#include "init.h"
#include "input.h"
#include "update.h"
#include "draw.h"

int main(void) {
    
    // 1. Inicializa Allegro e Carrega Assets
    if (!init_allegro_systems()) {
        return -1;
    }
    if (!load_all_assets()) {
        shutdown_game();
        return -1;
    }
    
    // 2. Define posições iniciais
    init_game_positions();
    
    // 3. Inicia o Jogo
    bool running = true;
    bool redraw = false;
    
    al_start_timer(timer);

    // 4. O LAÇO DE JOGO
    while (running) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(fila_eventos, &evento);

        // Define o processamento de input
        handle_input(&evento, &running);

        // Define a lógica (Cérebro)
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