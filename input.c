#include "input.h"
#include "game_state.h"

void handle_input (ALLEGRO_EVENT *evento, bool *running) {
    // --- FECHAR A JANELA (X) ---
    if (evento->type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
        *running = false;
    }

    // --- EVENTO MOVIMENTO MOUSE ---
    else if (evento->type == ALLEGRO_EVENT_MOUSE_AXES) {
        // Atualiza as coordenadas do mouse
        mouse_x = evento->mouse.x;
        mouse_y = evento->mouse.y;

        if (estado_do_jogo == STATE_MENU) {
            // Verifica se o mouse está sobre o botão "Jogar"
            if (mouse_x >= BOTAO_X1 && mouse_x <= BOTAO_X2 &&
                mouse_y >= BOTAO_JOGAR_Y1 && mouse_y <= BOTAO_JOGAR_Y2) {
                botao_selecionado = 1;
            }
            // Verifica se o mouse está sobre o botão "Sair"
            else if (mouse_x >= BOTAO_X1 && mouse_x <= BOTAO_X2 &&
                     mouse_y >= BOTAO_SAIR_Y1 && mouse_y <= BOTAO_SAIR_Y2) {
                botao_selecionado = 2;
            } 
            else {
                // Não está em nenhum
                botao_selecionado = 0;
            }
        }
    }
    
    // --- EVENTO CLIQUE DO MOUSE ---
    else if (evento->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        if (estado_do_jogo == STATE_MENU) {
            if (botao_selecionado == 1) {               // Clicou em "Jogar"
                estado_do_jogo = STATE_PLAYING;
            } else if (botao_selecionado == 2) {        // Clicou em "Sair"
                *running = false;
            }
        }
    }

    // --- EVENTO TECLADO ---
    else if (evento->type == ALLEGRO_EVENT_KEY_DOWN) {
        
        // --- Lógica de Interação (Tecla E) ---
        if (evento->keyboard.keycode == ALLEGRO_KEY_E) {
            
            // Se estamos JOGANDO, tentamos FALAR ou USAR PORTA
            if (estado_do_jogo == STATE_PLAYING && is_on_ground) {

                // 1. Tenta falar com NPC 
                // Calcula distância horizontal entre player e npc
                float dist_npc = fabs(player_x - npc_x);

                if (dist_npc < INTERACT_RANG && nivel_atual == 1) {
                    estado_do_jogo = STATE_TALKING;
                    dialogo_atual = "meow, meow meow... (Ola, meu nome eh Pecho Nego...)";
                }
                
                // 2. Tenta usar Porta
                float dist_porta = fabs(player_x - porta_x);
                if (dist_porta < INTERACT_RANG && nivel_atual == 1) {
                    // MUDA NIVEL
                    nivel_atual = 2;
                    //fundo_atual = fundo_nivel_2;        // Troca fundo para a floresta

                    // Reseta posições para o nível 2
                    player_x = 100.0;
                    player_y = 100.0;
                    is_on_ground = false;
                    camera_x = 0;
                }
            }
            // Se já estamos FALANDO, 'E' fecha dialogo
            else if (estado_do_jogo == STATE_TALKING) {
                estado_do_jogo = STATE_PLAYING;
            }
        }

        // --- LÓGICA DO 'ESC' (depende do estado) ---
        if (evento->keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
            if (estado_do_jogo == STATE_PLAYING) {
                estado_do_jogo = STATE_MENU;
            } else if (estado_do_jogo == STATE_MENU) {
                *running = false;
            }
        }

        // --- LÓGICA DO 'ENTER' (Menu e Game Over) ---
        if (evento->keyboard.keycode == ALLEGRO_KEY_ENTER) {
            if (estado_do_jogo == STATE_MENU) {
                estado_do_jogo = STATE_PLAYING;
            }
            else if (estado_do_jogo == STATE_GAME_OVER) {
                // Reseta o jogo e volta ao menu
                player_hp = PLAYER_MAX_HP;
                player_x = SCREEN_W / 2.0;
                player_y = SCREEN_H / 2.0;
                player_vy = 0;
                is_on_ground = false;
                estado_do_jogo = STATE_MENU;
                
                // Reseta nível se quiser voltar ao início completo
                nivel_atual = 1;
                fundo_atual = fundo_imagem;
                camera_x = 0;
            }
        }
    }
}
