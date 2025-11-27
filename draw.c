#include "draw.h"
#include "game_state.h"

void draw_game() {
    al_clear_to_color (al_map_rgb (0, 0, 0));

    switch (estado_do_jogo) {
        case STATE_MENU:
            // Desenha fundo menu
            al_draw_bitmap (menu_fundo_imagem, 0, 0, 0);

            // Definição cores dos botoes
            ALLEGRO_COLOR cor_jogar = al_map_rgb (100, 100, 100);
            ALLEGRO_COLOR cor_sair = al_map_rgb (100, 100, 100);
            ALLEGRO_COLOR cor_texto = al_map_rgb (255, 255, 255);

            if (botao_selecionado == 1) {
                cor_jogar = al_map_rgb (150, 150, 200);
            } else if (botao_selecionado == 2) {
                cor_sair = al_map_rgb (200, 150, 150);
            }

            // Desenha retangulos botoes
            al_draw_filled_rectangle (BOTAO_X1, BOTAO_JOGAR_Y1, BOTAO_X2, BOTAO_JOGAR_Y2, cor_jogar);
            al_draw_filled_rectangle (BOTAO_X1, BOTAO_SAIR_Y1, BOTAO_X2, BOTAO_SAIR_Y2, cor_sair);

            // Desenha texto por cima
            al_draw_text(font, cor_texto, SCREEN_W / 2, BOTAO_JOGAR_Y1 + 10, ALLEGRO_ALIGN_CENTER, "Jogar");
            al_draw_text(font, cor_texto, SCREEN_W / 2, BOTAO_SAIR_Y1 + 10, ALLEGRO_ALIGN_CENTER, "Sair");
               
            break;
                
        case STATE_PLAYING: {        
            // --- DESENHA O FUNDO (REPETICAO DA IMAGEM) ---
            int largura_bg = al_get_bitmap_width (fundo_atual);
            
            float bg_x = -(int) camera_x % largura_bg;

            while (bg_x < SCREEN_W) {
                al_draw_bitmap (fundo_atual, bg_x, 0, 0);
                bg_x += largura_bg;
            }

            // --- DESENHA CHAO COMPLETO ---
            if (chao_imagem) {
                int w_chao = al_get_bitmap_width (chao_imagem);
                int h_chao = al_get_bitmap_height (chao_imagem);

                float chao_draw_x = -(int)camera_x % w_chao;

                while (chao_draw_x < SCREEN_W) {
                    al_draw_bitmap (chao_imagem, chao_draw_x, SCREEN_H - h_chao, 0);
                    chao_draw_x += w_chao;
                }
            }
            
            // --- DESENHA PLATAFORMAS ---
            for (int i = 0; i < MAX_PLATAFORMAS; i++) {
                if (lista_plataformas[i].ativa) {
                    if (lista_plataformas[i].imagem) {
                        al_draw_bitmap (lista_plataformas[i].imagem, 
                                       lista_plataformas[i].x - camera_x, 
                                       lista_plataformas[i].y, 0);
                    } else {
                        // Desenha retângulo verde se não tiver imagem
                        al_draw_filled_rectangle (
                            lista_plataformas[i].x - camera_x, lista_plataformas[i].y,
                            lista_plataformas[i].x - camera_x + lista_plataformas[i].w,
                            lista_plataformas[i].y + lista_plataformas[i].h,
                            al_map_rgb(0, 200, 0)
                        );
                    }
                }
            }

            // --- DESENHA ESCADAS ---
            for (int i = 0; i < MAX_ESCADAS; i++) {
                if (lista_escada[i].ativa) {
                    // Cor marrom se não tiver imagem
                    ALLEGRO_COLOR cor_escada = al_map_rgb(139, 69, 19); 
                    
                    if (lista_escada[i].imagem) {
                         // Se tiver imagem, desenha ela esticada ou repetida?
                         // Vamos desenhar esticada simples por enquanto
                         al_draw_scaled_bitmap(lista_escada[i].imagem,
                            0, 0, al_get_bitmap_width(lista_escada[i].imagem), al_get_bitmap_height(lista_escada[i].imagem),
                            lista_escada[i].x - camera_x, lista_escada[i].y,
                            lista_escada[i].w, lista_escada[i].h, 0);
                    } else {
                        // Desenha barras laterais
                        al_draw_filled_rectangle(lista_escada[i].x - camera_x, lista_escada[i].y,
                                                 lista_escada[i].x - camera_x + 5, lista_escada[i].y + lista_escada[i].h, cor_escada);
                        al_draw_filled_rectangle(lista_escada[i].x + lista_escada[i].w - 5 - camera_x, lista_escada[i].y,
                                                 lista_escada[i].x + lista_escada[i].w - camera_x, lista_escada[i].y + lista_escada[i].h, cor_escada);
                        
                        // Desenha degraus a cada 20px
                        for(int y = 0; y < lista_escada[i].h; y+=20) {
                             al_draw_filled_rectangle(lista_escada[i].x - camera_x, lista_escada[i].y + y,
                                                      lista_escada[i].x + lista_escada[i].w - camera_x, lista_escada[i].y + y + 5, cor_escada);
                        }
                    }
                }
            }

            // --- DEFINE A FLAG DE ESPELHAMENTO ---
            int flags = face_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL;

            if (nivel_atual == 1) {
                al_draw_bitmap (npc_dormindo_image, npc_x - camera_x, npc_y, 0);
            }

            // ---DESENHA INIMIGOS ---
            for (int i = 0; i < MAX_INIMIGOS; i++) {
                if (lista_inimigos[i].ativo) {
                    int flags_inimigo = (lista_inimigos[i].direcao == -1) ? ALLEGRO_FLIP_HORIZONTAL : 0;

                    al_draw_bitmap (
                        lista_inimigos[i].imagem,
                        lista_inimigos[i].x - camera_x,
                        lista_inimigos[i].y,
                        flags_inimigo
                    );
                }
            }

            // --- PISCAR QUANDO ESTÁ INVENCIVEL (APÓS TOMAR DANO) ---
            bool draw_player = true;
            if (invicibility_timer > 0) {
                // Pisca a cada 6 ticks
                if ((invicibility_timer / 6) % 2 == 0) {
                    draw_player = false;
                }
            }

            // --- ESCOLHE QUAL IMAGEM DESENHAR ---
            if (draw_player) {      //Desenha apenas quando parar de piscar
                float player_screen_x =  player_x - camera_x;      //Posicao na tela
                if (is_crouching) {
                    al_draw_bitmap (player_crouch_image, player_screen_x, player_y, flags);
                } 
                else if (!is_on_ground) {
                    al_draw_bitmap (player_jumping_frames[current_jump_frame], player_screen_x, player_y, flags);
                }
                else if (is_running) {
                    al_draw_bitmap (player_running_frames[current_run_frame], player_screen_x, player_y, flags);
                } else {
                    al_draw_bitmap (player_image, player_screen_x, player_y, flags);
                }
            }

            // --- DESENHA BARRA DE VIDA (HUD) ---
            al_draw_filled_rectangle (10, 10, 110, 30, al_map_rgb (100, 0, 0));
            al_draw_filled_rectangle (10, 10, 10 + (player_hp * 10), 30, al_map_rgb (0 ,255, 0));

            break;
        }

        // --- ESTADO DE FALA NPC ---
        case STATE_TALKING: {
            // Desenha o jogo normalmente ("pausar" tela)
            al_draw_bitmap (fundo_imagem, -camera_x, 0, 0);
            al_draw_bitmap (npc_image, npc_x - camera_x, npc_y - 60, 0);
            
            int flags1 = face_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL;

            // --- DESENHA CHAO COMPLETO ---
            if (chao_imagem) {
                int w_chao = al_get_bitmap_width (chao_imagem);
                int h_chao = al_get_bitmap_height (chao_imagem);

                float chao_draw_x = -(int)camera_x % w_chao;

                while (chao_draw_x < SCREEN_W) {
                    al_draw_bitmap (chao_imagem, chao_draw_x, SCREEN_H - h_chao, 0);
                    chao_draw_x += w_chao;
                }
            }
            
            // --- DESENHA PLATAFORMAS ---
            for (int i = 0; i < MAX_PLATAFORMAS; i++) {
                if (lista_plataformas[i].ativa) {
                    if (lista_plataformas[i].imagem) {
                        al_draw_bitmap (lista_plataformas[i].imagem, 
                                       lista_plataformas[i].x - camera_x, 
                                       lista_plataformas[i].y, 0);
                    } else {
                        // Desenha retângulo verde se não tiver imagem
                        al_draw_filled_rectangle (
                            lista_plataformas[i].x - camera_x, lista_plataformas[i].y,
                            lista_plataformas[i].x - camera_x + lista_plataformas[i].w,
                            lista_plataformas[i].y + lista_plataformas[i].h,
                            al_map_rgb(0, 200, 0)
                        );
                    }
                }
            }

            // Desenha personagem deslocado
            float player_screen_x = player_x - camera_x;
           
            if (is_crouching) {
                al_draw_bitmap (player_crouch_image, player_screen_x, player_y, flags1);
            } 
            else if (!is_on_ground) {
                al_draw_bitmap (player_jumping_frames[current_jump_frame], player_screen_x, player_y, flags1);
            }
            else if (is_running) {
                al_draw_bitmap (player_running_frames[current_run_frame], player_screen_x, player_y, flags1);
            } else {
                al_draw_bitmap (player_image, player_screen_x, player_y, flags1);
            } 

            if (is_crouching) {
                al_draw_bitmap (player_crouch_image, player_x, player_y, flags1);
            } else {
                al_draw_bitmap (player_image, player_x, player_y, flags1);
            }
                    
            // Desenha caixa de dialogo
            al_draw_filled_rectangle (10, 10, 110, 30, al_map_rgb (100, 0, 0));
            al_draw_filled_rectangle (10, 10, 10 + (player_hp * 10), 30, al_map_rgb (0, 255, 0));    

            ALLEGRO_COLOR cor_caixa = al_map_rgba (0, 0, 0, 150);
            
            al_draw_filled_rectangle (10, 10, SCREEN_W - 10, 100, cor_caixa);
            
            // Desenha texto do dialogo
            al_draw_text (font_dialogo, al_map_rgb (255, 255, 255),
                        SCREEN_W / 2, 30, ALLEGRO_ALIGN_CENTER, dialogo_atual);
            
            al_draw_text (font_dialogo, al_map_rgb (200, 200, 200),
                        SCREEN_W / 2, 60, 
                        ALLEGRO_ALIGN_CENTER, "(Pressione 'E' para fechar)");
            break;
        }

        case STATE_GAME_OVER:
            al_draw_bitmap (game_over_imagem, 0, 0, 0);       

            al_draw_text (font, al_map_rgb (0, 0, 0),
                        SCREEN_W / 2, SCREEN_H / 2 - 40,
                        ALLEGRO_ALIGN_CENTER, "GAME OVER");
            al_draw_text (font, al_map_rgb (255, 255, 255),
                        SCREEN_W / 2, SCREEN_H / 2 + 20,
                        ALLEGRO_ALIGN_CENTER, "Pressione ENTER para voltar ao Menu");
            break;
    }

    // --- DEBUG: MOSTRAR POSICAO MOUSE ---
    float mouse_mundo_x = mouse_x + camera_x;
    float mouse_mundo_y = mouse_y;

    char texto_debug[100];
    sprintf (texto_debug, "Mouse Tela: %d, %d | Mouse Mundo: %.0f, %.0f",
            mouse_x, mouse_y, mouse_mundo_x, mouse_mundo_y);
    
    al_draw_filled_rectangle (0, 0, 400, 20, al_map_rgb (0, 0, 0));
    al_draw_text (font_debug, al_map_rgb (255, 255, 0), 10, 0, 0, texto_debug);

    // Mostra o desenho feito
    al_flip_display();
}