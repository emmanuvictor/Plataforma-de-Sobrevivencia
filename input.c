#include "input.h"
#include "game_state.h"
#include "init.h"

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

        // Logica Menu Principal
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

        // Logica Pause
        else if (estado_do_jogo == STATE_PAUSE) {
            if (mouse_x >= BOTAO_X1 && mouse_x <= BOTAO_X2) {
                
                // Botao 1: Continuar
                if (mouse_y >= PAUSE_BOTAO_Y1 && mouse_y <= PAUSE_BOTAO_Y1 + PAUSE_BOTAO_ALTURA) {
                    botao_selecionado = 1;
                } 
                // Botao 2: Voltar Menu
                else if (mouse_y >= PAUSE_BOTAO_Y2 && mouse_y <= PAUSE_BOTAO_Y2 + PAUSE_BOTAO_ALTURA) {
                    botao_selecionado = 2;
                } 
                // Botao 3: Sair Jogo
                if (mouse_y >= PAUSE_BOTAO_Y3 && mouse_y <= PAUSE_BOTAO_Y3 + PAUSE_BOTAO_ALTURA) {
                    botao_selecionado = 3;
                } 
            } else {
                botao_selecionado = 0;
            }

        }
    }
    
    // --- EVENTO CLIQUE DO MOUSE ---
    else if (evento->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        if (estado_do_jogo == STATE_MENU) {
            if (botao_selecionado == 1) {               // Clicou em "Jogar"
                estado_do_jogo = STATE_PLAYING;
            } 
            else if (botao_selecionado == 2) {        // Clicou em "Sair"
                *running = false;
            }
        }
        else if (estado_do_jogo == STATE_PAUSE) {
            if (botao_selecionado == 1) {
                estado_do_jogo = STATE_PLAYING;
            }
            else if (botao_selecionado == 2) {
                estado_do_jogo = STATE_MENU;
                init_game_positions();
            } 
            else if (botao_selecionado == 3) {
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
                float dist_npc = fabs (player_x - npc_x);

                if (dist_npc < INTERACT_RANG && nivel_atual == 1) {
                    estado_do_jogo = STATE_TALKING;

                    // --- LOGICA QUEST ---
                    if (tem_pocao) {
                        dialogo_atual = "Oh! Voce me trouxe um chocolate!";
                        player_hp = PLAYER_MAX_HP;
                        tem_pocao = false;
                    }
                    else if (player_hp == PLAYER_MAX_HP) {
                         dialogo_atual = "Estou me sentindo otimo agora, obrigado!";
                    }
                    else {
                        dialogo_atual = "Estou doente... preciso da pocao azul que esta na floresta.";
                    }
                }

                float dist_porta = fabs (player_x - porta_x);
                if (dist_porta < 50.0) {
                    estado_do_jogo = STATE_VICTORY;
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
                estado_do_jogo = STATE_PAUSE;
                botao_selecionado = 0;
            } 
            else if (estado_do_jogo == STATE_PAUSE) {
                estado_do_jogo = STATE_PLAYING;
            }
            else if (estado_do_jogo == STATE_TALKING) {
                estado_do_jogo = STATE_PLAYING;
            }
            else if (estado_do_jogo == STATE_MENU) {
                *running = false;
            }
        }

        // --- LÓGICA DO 'ENTER' ---
        if (evento->keyboard.keycode == ALLEGRO_KEY_ENTER) {
            if (estado_do_jogo == STATE_MENU) {
                init_game_positions();
                estado_do_jogo = STATE_PLAYING;
            }
            else if (estado_do_jogo == STATE_GAME_OVER || estado_do_jogo == STATE_VICTORY) {
                // Reseta o jogo e volta ao menu
                init_game_positions();

                player_hp = PLAYER_MAX_HP;
                
                estado_do_jogo = STATE_MENU;
                
                // Reseta nível se quiser voltar ao início completo
                nivel_atual = 1;
                fundo_atual = fundo_imagem;
                camera_x = 0;
            }
        }
    }
}